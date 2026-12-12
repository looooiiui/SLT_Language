/** 这里是Slt解析器，语法分析器 */
#ifndef SLT_PARSER_H
#define SLT_PARSER_H
#define SLT_PARSER_VERSION

/** 系统库导入 */
#include <string>
#include <stddef.h>
/** Slt语言库导入 */
#include <token/Token.h>
#include <debugSystem/DebugSystem.h>
#include <sltStream/SltStream.h>
#include <utils/tokenUtil/TokenUtil.h>
#include <ast/Ast.h>

/** Slt语言解释器的当前解析位置，用于控制Token消费
 * 这是给Slt内部用的位置，其余的代码位置已经在Token中标注
 * 目前只需要偏移指针，位置已经由lexer分配好了
 */
struct ParserPos{
    size_t m_sOffset;
};

/** Slt语言的解释器，语法分析器 */
class SltParser{
private:
    /** 当前解析到的token位置(单个文件内) */
    ParserPos m_pParserPos;
    /** 当前存储的tokens */
    std::vector<token> m_vtokens;
    /** 调试系统 */
    SltDebugSystem* m_pDebugSystem = nullptr;
    /** 语法解析器持有的AST树
     * 这里还不需要构造，等调用方法后构造
     * 内存管理全部交给Ast树 */
    Ast* m_pAst = nullptr;
    /** 语法解析器检测当前的token */
    token Peer() const;
    /** 语法解析器消费器，消费当前的,不需要标记位置，这里不换行 */
    void Consume();
    /** 语义匹配器 */
    void Match(TokenType except);
    /** 欲检查匹配器 */
    bool Check(TokenType checkType);
    /** 返回Parser的表达式 */
    Express* ParserExpr();
    /** 返回当前Token对应的语句(递归下降) */
    Statement* ParserStatement();  
    /** 各种Parser构造语法 */
    /** If语句构造语法 */
    Statement* ParserIfStatement();
    /** For循环语句构造语法 */
    Statement* ParserForStatement();
    /** While循环语句构造语法 */
    Statement* ParserWhileStatement();
    /** Return语句构造语法 */
    Statement* ParserReturnStatement();
    /** 局部语句构造语法 */
    Statement* ParserBlockStatement();
    /** 变量声明构造语法 */
    Statement* ParserVarDeclaredStatement();
    /** 表达式语句构造语法 */
    Statement* ParserExprStatement();
    /** 构造AST解析树的内存
     * 执行完内存创建后请调用构建Ast语法树的功能
     * 需要parser已经带有tokens, 以及调试系统
     * 解析器会在构造AST树的过程中进行语法分析
    */ 
    void ConstructAstMemory();
    /** 构建Ast树(注意这里不是Ast类，是根节点构架完后给Ast类赋值) */
    void ConstructAst();

public:
    /** 默认构造和析构 */
    SltParser() = default;
    ~SltParser();
    /** 带初始tokens的构造 */
    explicit SltParser(std::vector<token> tokens);
    /** 带初始tokens与调试系统的构造 */
    explicit SltParser(std::vector<token> tokens, SltDebugSystem* debugSystem);
};

#endif