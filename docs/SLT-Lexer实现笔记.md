# 手写一个词法分析器：SLT 语言 Lexer 的实现笔记

这是自研语言 SLT 的第一篇实现记录。SLT 的编译流水线是 `源码字符串 → Lexer → token 流 → Parser → AST`，这篇只谈最前面那一段：怎么把一串字符切成有类型的词元。

选择自己写而不是用 Flex 之类的生成器，理由很朴素：位置信息（行、列）必须精确，报错要指到列上；关键字表以后要能在运行时扩展；而且词法阶段的每个字符分支我都想自己控制，方便之后做增量解析。代价是每个边界条件都得自己踩一遍 —— 下面第八节会看到，确实踩了不少。

## 一、Lexer 的输入输出契约

输入是整段源码文本，输出是 `std::vector<token>`。位置信息由 Lexer 全权负责，Parser 只握一个下标往后走，这样一来任何语法错误都能回溯到行列号。

```cpp
struct token{
    TokenType m_ttype;      // 词元类型
    std::string m_stext;    // 词元原文
    size_t m_iline;         // 行
    size_t m_iRow;          // 列
};
```

流的结尾固定产出一个 `TokenType::Eof`，原文写成 `"none"`。这个哨兵很关键：上层的循环可以是 `do { t = NextToken(); } while (t.m_ttype != Eof)`，递归下降里也可以用 "看一眼是不是 Eof" 来决定要不要继续，不需要知道文本长度。

## 二、类的分层：九个函数，三层职责

`SltLexer` 私有成员只有三样：待解析文本、当前位置、产出数组。函数按职责分三层。

| 层   | 函数                                                         | 职责                           |
| --- | --- | --- |
| 字符层 | `Peek(offset)`                                             | 看当前或后面第 N 个字符，越界返回 `nullopt` |
| 字符层 | `Consume(nextLineFlag)`                                    | 前进一格，顺带维护行列                  |
| 分类层 | `SkipWhiteSpace`                                           | 吃掉连续空白，处理 CRLF               |
| 分类层 | `ReadNumber` / `ReadString` / `ReadIdent` / `ReadOperator` | 四种词元的专用读取器                   |
| 调度层 | `NextToken`                                                | 按首字符分派到对应读取器                 |
| 调度层 | `GetLexerTokenVector`                                      | 循环拉取直到 Eof，收尾重置位置            |

分层的意义在于调度器只需要回答 "这个字符像什么"，具体怎么吃交给读取器，读取器只管自己那段字符的边界，不关心别人。

## 三、字符层：为什么 Peek 返回 optional

```cpp
std::optional<unsigned char> SltLexer::Peek(int offset = 0) const{
    if (m_sSourcePos.m_sOffset + offset >= m_sSinglefileText.size()){
        return std::nullopt;
    }
    return static_cast<unsigned char>(m_sSinglefileText[m_sSourcePos.m_sOffset + offset]);
}
```

两个决定值得说明。

用 `optional` 而不是返回 `'\0'` 当哨兵：源码里完全可能合法出现 `'\0'`（至少字符串里可以），拿它当终止标志会让 "读到结尾" 和 "读到空字符" 混成一件事。`nullopt` 表达的是 "没有这个位置"，语义干净。

返回值定成 `unsigned char` 而不是 `char`：`isdigit`、`isalpha` 这类 C 库函数吃的是 `int`，如果传进去的是负值（UTF-8 中文字节在 `signed char` 下全是负数），标准里的行为是未定义。先窄化成无符号再提升，就不用担心这个坑。

`Consume` 则做了两件事：偏移前进一格，列号加一；如果 `nextLineFlag` 为真，再判断当前字符是不是换行符，是就把行号加一。

```cpp
if (nextLineFlag){
    if (currentChar == lineFeed || currentChar == carriageReturn){
        m_sSourcePos.m_sLine += 1;
    }
}
m_sSourcePos.m_sOffset += 1;
m_sSourcePos.m_iRow += 1;
```

注意列号是无条件加一的 —— 也就是说 "列号什么时候归零" 这件事，`Consume` 自己不做，交给调用者决定。这个隐式约定正是第八节"还没修的"里那条列号问题的来源。

顺带一个隐患：`Peek` 的默认参数 `= 0` 写在 `.cpp` 的定义上，头文件里的声明是 `Peek(int offset) const`，没有默认值。目前所有调用都在 `lexer.cpp` 内部、并且都在定义之后，所以能编译；一旦外部想调 `Peek()` 就会报参数不足。默认值应该挪到头文件里。

## 四、空白处理：CRLF 的 "先加后减"

空白跳过是整个 Lexer 里唯一需要区分 CR 和 LF 的地方。思路是：遇到 `\r`，先按换行消费掉，然后偷看下一个字符是不是 `\n`，是就一起消费，但因为 `Consume(true)` 已经给 `\r` 加过一次行号，所以对 `\n` 的那次要做一次反向操作。

```cpp
if (kind == WhiteSpaceKind::CarriageReturn){
    Consume(true);                                  // \r：行号 +1
    auto nextOpt = Peek();
    if (nextOpt && nextOpt.value() == lineFeed){
        m_sSourcePos.m_sLine -= 1;                  // \r\n 只算一行
        Consume(true);                              // 消费 \n
    }
    m_sSourcePos.m_iRow = 1;                        // 列号归 1
}
else{
    Consume(true);
}
```

CRLF 走这条路径是对的。问题在 `else` 分支：单独的 `\n`（Linux 换行）只做了 `Consume(true)`，行号加一，但**列号从来没有归零**。实测结果如下，同样两行代码，只有换行符不同。

| 源码换行   | 第二行 `num` 的位置 |
| --- | --- |
| `\r\n` | L2 C1         |
| `\n`   | L2 C12        |

所以这个后撤式的写法其实是在补自己前一步的设计：如果 `Consume` 里只对 `\n` 计行、把 `\r` 当普通空白吃掉，CRLF 和 LF 都能一行代码搞定，不需要 `-= 1`。

## 五、五张表，以及函数内 static

字符分类不写 `switch`，而是查表。一共五张，成对出现：

| 表                               | 方向                | 内容                          |
| --- | --- | --- |
| `GetWhiteSpaceMappingCT` / `TC` | 字符 ↔ 类型           | 空格、`\n`、`\r`、`\v`、`\f`、`\t` |
| `GetNormalConstCT` / `TC`       | 字符 ↔ 类型           | `'`、`"`、`.`、`_`、`-`          |
| `GetTokenTypeCT` / `TC`         | 字符串 ↔ `TokenType` | 关键字与全部运算符                   |

用自己写的 `SltMap` 而不是 `std::unordered_map`，原因有三个：需要双向表（字符→类型、类型→字符），`unordered_map` 得写两个；构造函数接受 `initializer_list`，表可以像字面量一样贴出来，改语言时只动一处；顺序稳定，打印调试时不会乱序。

这里有个真实的坑，代码注释里也留着：`SltMap` 的构造函数默认参数是 `SltDebugSystem::GetInstance()`，而单例内部有 `std::mutex`。如果把映射表写成全局或静态成员，它们会在静态初始化阶段构造，那时单例的锁还没准备好，直接崩在启动前。

解决办法是把 `static` 挪进函数体：

```cpp
SltMap<std::string, TokenType>& GetTokenTypeCT(){
    static SltMap<std::string, TokenType> inst{ ... };
    return inst;
}
```

函数内 static 的初始化推迟到第一次调用，此时运行时已经跑起来了，锁一定是好的。

不过 `SltMap::Find` 本身是线性扫描 —— 它为了去重维护了 `unordered_set`，但查找时没用：

```cpp
for (auto const &elem : m_vElements){
    if (elem.m_tKey == key) return elem.m_tValue;
}
```

关键字表六十来项，每个标识符都要扫一遍，量级上其实扛得住；但既然已经有哈希集合，查找也走哈希是几乎零成本的优化。词法阶段是全程序最热的循环，这里的常数会一路乘到编译时间上。

## 六、四个 Reader

### 数字：两个 flag 的状态机

数字读取靠两个布尔值约束形态：`dotFlag` 最多出现一次小数点，`hyphonFlag` 最多出现一次负号且只能在开头。

读完第一个数字之后 `hyphonFlag` 就置真，这保证了 `1-2` 里的减号不会继续被这个循环吃掉。遇到重复的小数点，不会抛异常，而是记一条错误日志、把已经读到的部分照常产出一个 `Number`。这是刻意的错误恢复策略：编译器的报错应该 "攒够了再一起说"，而不是遇到第一个错就 `exit`。

目前不支持的形态：十六进制、下划线分隔的数字（`1_000`）、以小数点开头的浮点（`.5` 会被切成 `Dot` + `Number(5)`）。

### 字符串：按引号类型配对

先吃掉左引号，记住它的类型，之后循环只认同类型的右引号，中间的字符原样入缓冲。双引号和单引号在这个阶段没有语义差别，都产出 `String`，是不是字符字面量交给 Parser 决定。

没有做转义处理，这是一个明确的欠账：`"a\"b"` 会在 `\"` 的引号处提前闭合，剩下的部分重新切词，最后切出三个怪异的 token。

也没有做 "字符串内换行要计行号"——`ReadString` 里调用的是 `Consume(false)`，字符串里真出现换行，行号不会增加，之后所有 token 的行号都会偏。

### 标识符：切完再查表回填类型

标识符的读取是两段式：先纯按字符类切出一个连续的字母、数字、下划线串（不能以数字开头这一点由 `NextToken` 的分派保证），切完再查 `GetTokenTypeCT()`。查到了就把 `Ident` 升级成对应关键字类型（`If`、`For`、`While`、`Class`、`Return`……），查不到就保持 `Ident`。

```cpp
std::optional<TokenType> mayerType = GetTokenTypeCT().Find(buf);
if (mayerType.has_value()){
    return token(mayerType.value(), buf, startLine, startRow);
}
return token(TokenType::Ident, buf, startLine, startRow);
```

这种 "先切后判" 的顺序让关键字不需要在字符级做特殊处理，加关键字只改表、不改代码，是正确的抽象。

需要注意表里目前只有 `num`、`str` 两个类型关键字，没有 `int`。所以 `for(int i = 0; ...)` 里的 `int` 会被切成普通标识符 —— 这在语法分析阶段就会变成 "期望类型标识符，得到了 Ident" 的歧义，得等表补齐。

### 运算符：两字符前瞻

运算符的读取是 "先吃一个，再偷看一个"：

```cpp
buf.push_back(currentChar);                 // 第一个字符已消费
std::optional<unsigned char> second = Peek();
if (second){
    buf.push_back(second.value());
    auto maybe = GetTokenTypeCT().Find(buf); // 先试两字符
    if (maybe.has_value()){
        Consume(false);                      // 命中就吃掉第二个
        return token(maybe.value(), buf, startLine, startRow);
    }
    buf.pop_back();                          // 不命中回退
}
```

最长匹配只有两个字符，所以 `>>=`、`<<=` 这类三字符组合不在覆盖范围：`>>=` 会被切成 `RShift` + `Assign`。要支持就得把前瞻扩成循环，同时准备好回退。

遇到表里没有的字符（比如 `$`、`@`），会记错误日志并返回 `Unknown`，但因为第一个字符已经消费掉了，循环不会卡死。这点比 "报错但不前进" 要安全得多。

## 七、调度：NextToken 的判定顺序

分派只看首字符，顺序有讲究：

```cpp
if (isdigit(nextChar) || (是 '-' && isdigit(Peek(1).value_or(false)))){
    return ReadNumber();          // 负数靠前瞻一个字符认出来
}
else if (是引号){
    return ReadString();
}
else if (isalpha(nextChar) || nextChar == '_'){
    return ReadIdent();
}
else{
    return ReadOperator();        // 剩下的全是符号
}
```

负数的识别放在数字分支里，靠 `Peek(1)` 判断 "-" 后面是不是数字。这样 `-1` 是负数，而单独的 `-` 会掉进最后一个分支，交给运算符表匹配成 `Minus`、`Dec` 或 `Minus_Eq`。但只靠 `Peek(1)` 还不够——`a-1` 的减号后面也是数字，所以还得知道前一个 token 是不是操作数，这正是第八节踩进去的地方。

`GetLexerTokenVector` 负责收尾：拉到 `Eof` 之后把行列和偏移重置回 1/1/0，方便同一个 Lexer 处理下一个文件。

## 八、实测：修好两处，又踩进一个新坑

第一轮把主程序那段样例编译跑起来，第一条 token 都没切出来就崩了：

```text
terminate called after throwing an instance of 'std::bad_optional_access'
```

逐字符二分定位，崩在首字符 `n` 上——也就是说这个 Lexer 当时**任何不以数字开头的源码都会崩**。根因是第七节那行负数判断里的 `GetNormalConstTC().Find(NormalConstKind::Hyphen).value()`：`Hyphen` 这个枚举存在，`ReadNumber` 里也有处理它的 `case`，但**两张 `NormalConst` 表里都没有 `'-'` 这一项**。`Find` 返回 `nullopt`，`.value()` 直接抛异常；而 `||` 是短路的，只有首字符是数字时右边才不求值，正好把"崩"和"不崩"分成了两类输入。

补两行映射就好了，两张表必须同步——只补 TC 的话，`NextToken` 会认成负数交给 `ReadNumber`，而 `ReadNumber` 在 `'-'` 处查 CT 查不到，立刻退出并切出一个空文本的 `Number`：

```cpp
/** 字符 -> 类型 */
{'-', NormalConstKind::Hyphen},
/** 类型 -> 字符 */
{NormalConstKind::Hyphen, '-'},
```

同一轮还修掉了标识符不能含数字的疏漏，`ReadIdent` 里的字符类判定从 `!isalpha` 改成 `!isalpha && !isdigit`，`abc123` 现在是完整的一个 `Ident`。

补完之后样例跑通了，真实输出（节选，"类型"这一栏下面会解释为什么有的显示 `Unknown`）：

| 序号 | 原文 | 位置 |
| --- | --- | --- |
| 0 | `num` | L1 C1 |
| 1 | `UseNumA` | L1 C5 |
| 3 | `10` | L1 C15 |
| 10 | `for` | L1 C35 |
| 18 | `<=` | L1 C52 |
| 22 | `++` | L1 C60 |
| 38 | `+` | L1 C114 |
| 41 | `none` | L1 C124 |

### 新坑一：拿字符偏移当 token 下标

为了区分 `a-1` 里的减号，负数判断里加了一段"看前一个 token"的逻辑：

```cpp
!GetTokenTypeTC().Find(m_vTokenVector.at(m_sSourcePos.m_sOffset - 1).m_ttype).has_value()
```

`m_sOffset` 是源码里的**字节位置**，`m_vTokenVector` 的下标是**token 序号**，两者不是一个坐标系。`x = -1;` 里 `-` 在第 5 个字节，此刻 vector 里只有 3 个 token，`at(4)` 直接抛 `std::out_of_range`，没人捕获，程序 terminate。

实测这一行能打崩三个最常见不过的写法：

| 输入 | 结果 |
| --- | --- |
| `x = -1;` | `vector::_M_range_check: __n (which is 3) >= this->size() (which is 2)` |
| `f(1, -2);` | `vector::_M_range_check: __n (which is 4) >= this->size() (which is 4)` |
| `10-3;` | `vector::_M_range_check: __n (which is 1) >= this->size() (which is 1)` |

取前一个 token 的正确写法是 `m_vTokenVector.back()`，下标天然就是"最后一个"，不需要任何偏移换算。

### 新坑二：判断方向写反了

同一行的判定条件也不对。注释写的是"不是赋值就不是数字"，代码写的是 `!Find(prevType).has_value()`，也就是"前一个 token 不在 `GetTokenTypeTC` 里"。

问题在于 TC 表存的是关键字和运算符，所以这个条件为真的场景是"前一个 token 是 `Ident`、`Number`、`String`"——恰好都是操作数，正是**该把它当减号**的时候。反过来 `=`、`,`、`(` 这些真正允许负号的位置全被判成 false。方向整好反了，注释和代码互相矛盾，看哪边都会写错。

要判断的不是"前一个是不是运算符"，而是"前一个能不能作为表达式结尾"：

```cpp
bool prevIsOperand = false;
if (!m_vTokenVector.empty()){
    switch (m_vTokenVector.back().m_ttype){
        case TokenType::Number:
        case TokenType::String:
        case TokenType::Ident:
        case TokenType::RParen:
        case TokenType::RBracket:
        case TokenType::RCurlyBracket:
            prevIsOperand = true;
            break;
        default:
            break;
    }
}
```

然后负数分支末尾加 `&& !prevIsOperand`。改完的实测对比：

| 输入 | 修复前 | 修复后 |
| --- | --- | --- |
| `-1;` | `Minus` + `Number(1)` | `Number(-1)` |
| `x = -1;` | 抛 `out_of_range` | `Number(-1)` |
| `f(1, -2);` | 抛 `out_of_range` | `Comma` + `Number(-2)` |
| `a-1;` | `Ident(a)` + `Number(-1)` | `Ident(a)` + `Minus` + `Number(1)` |
| `10-3;` | 抛 `out_of_range` | `Number(10)` + `Minus` + `Number(3)` |
| `i--;` | `Dec` | `Dec` |

`x = -a` 依然切出 `Minus` + `Ident(a)`，这是对的：词法层只在 `-` 后面紧跟数字时把符号吃进数字里，一元减号交给语法层处理。同理 `-1` 出现在文件第一个 token 时也能正常识别，因为此时 `m_vTokenVector` 为空，`prevIsOperand` 保持 false。

### 还没修的

| 现象 | 根因 | 影响 |
| --- | --- | --- |
| LF 换行后列号不归零 | 只有 CR 分支做 `m_iRow = 1` | 报错定位到错误的列 |
| `// note` 切成两个 `Slash` + `Ident` | 没有注释处理 | 注释语法还没进词法 |
| `"a\"b"` 切成三个 token | 没有转义 | 字符串内容截断 |
| 连续调用 `GetLexerTokenVector` 返回两份 | 没清 `m_vTokenVector` | 目前主程序只调一次，尚未暴露 |
| `变量` 变成六个 `Unknown` | 逐字节判断，没做 UTF-8 解码 | 中文标识符不可用 |

另外还有两个只影响调试、不影响切词的地方。

`TokenUtil::MakeTokenString` 的 `switch` 漏了 `Plus`、`Minus`、`Semicolon`、`LParen`、`RParen`、`LCurlyBracket`、`KindString` 等一堆分支，全都落进 `default` 返回 `Unknown`。所以打印出来的 `+`、`;`、`(` 看着像切错了，其实类型是对的，只是翻译函数不认得。排查问题时这种 "假报错" 最耗时间。

`GetLexerTokenVector` 重置了位置但没清 `m_vTokenVector`。连续调用两次，第二次返回十二个 token（两份六个）—— 目前主程序只调一次所以没暴露，但这是个定时炸弹。

## 九、下一步打算改的地方

1. 位置模型从"当前行/列"改成每个 token 带 `Span{start, end}`。错误提示要能画下划线，光有起点不够。

2. 给 `LexerUtil` 加一张用例表：每种 token 类型至少一条正常用例加一条边界用例，`abc123`、`a-1`、`-1`、`x = -1`、CRLF、未闭合字符串都得进去。回头看这两轮的坑，一条 `"num a = 1;"` 就能拦住第一次崩溃，一条 `"x = -1;"` 就能拦住第二次——纯靠手点样例是拦不住的。

3. 补注释（`//` 和 `/* */`）与字符串转义。两者都要在 `SkipWhiteSpace` / `ReadString` 里单独开分支，塞不进现有的表驱动逻辑。

4. 把 `SltMap::Find` 换成哈希查找，或者至少给关键字表按首字符分桶。

5. UTF-8 标识符：先按 UTF-8 解码成码点再判类别，而不是逐字节喂 `isalpha`。

6. 更长远地看，一元减号更适合放在语法层：词法层永远只产出 `Minus`，Parser 在"期望操作数"的位置看到 `Minus` 就当一元运算符。那样 `-1`、`a-1`、`x = -1` 三种场景不需要任何上下文猜测，也不会再出现这一轮的问题。

下一篇写 Parser：递归下降怎么处理表达式优先级，以及 AST 节点为什么放在 `SltArena` 里而不是 `new` 出来。
