/** 这里是Slt解释器的具体实现 */
/** Slt语言库引入 */
#include <parser/Parser.h>
#include <debugSystem/DebugSystem.h>
#include <sltStream/SltStream.h>
#include <utils/tokenUtil/TokenUtil.h>
#include <token/Token.h>

/** 获取下一个token，用于解析(不进游标) */
token SltParser::Peer() const{
    /** 检查下一个token是否在数组范围内 */
    size_t tokenSize = m_vtokens.size();
    /** 不是返回 EOF */
    if (m_pParserPos.m_sOffset >= tokenSize){
        /** 确认调试系统的存在 */
        if (m_pDebugSystem != nullptr){
            /** 返回日志 */
            m_pDebugSystem->DebugSystemConsoleWrite(
                "SltParser/Peer",
                SltStream::MakeFormatString(
                    "解析到当前位置: ",
                    m_pParserPos.m_sOffset,
                    " 超出数组大小"
                ),
                DebugSystemKind::DEBUG_SYSTEM_DEBUG
            );
        }
        /** 直接返回当前token为EOF */
        return token(TokenType::Eof, "", 0, 0);
    }
    /** 返回当前token */
    return m_vtokens.at(m_pParserPos.m_sOffset);
}

/** 语法解析器消费器，消费当前的(游标前进),不需要标记位置，这里不换行 */
void SltParser::Consume(){
    /** 检查下一个token是否在数组范围内 */
    size_t tokenSize = m_vtokens.size();
    /** 不是返回 EOF */
    if (m_pParserPos.m_sOffset >= tokenSize){
        /** 确认调试系统的存在 */
        if (m_pDebugSystem != nullptr){
            /** 返回日志 */
            m_pDebugSystem->DebugSystemConsoleWrite(
                "SltParser/Consume",
                SltStream::MakeFormatString(
                    "解析到当前位置: ",
                    m_pParserPos.m_sOffset,
                    " 超出数组大小, 停止消费 "
                ),
                DebugSystemKind::DEBUG_SYSTEM_DEBUG
            );
        }
        /** 停止消费当前token */
        return;
    }
    /** 正常消费当前token */
    m_pParserPos.m_sOffset += 1;
}

/** parser匹配器，用于检查下一个token类型
 * 检查后如果匹配则消费掉，进入解析器对应的语句解析
 */
void SltParser::Match(TokenType except){
    /** 获取当前token是否匹配预期token */
    bool isMatch = Check(except);
    /** 如果不符合预期则报错位置 */
    if (!isMatch){
        /** 检查调试系统是否可用 */
        assert(m_pDebugSystem && "调试系统不可用，当前为空");
        /** 可用则报错 */
        m_pDebugSystem->DebugSystemConsoleWrite(
            "SltParser/Match",
            SltStream::MakeFormatString(
                "语法错误，位置: ",
                "(", Peer().m_iline, ",", Peer().m_iRow,")"
            ),
            DebugSystemKind::DEBUG_SYSTEM_ERROR
        );
    }
    /** 符合预期则消费当前token */
    Consume();
}

/** parser匹配器，用于检查下一个token类型，不报错 */
bool SltParser::Check(TokenType expect){
    /** 获取当前token(不吃，检查token) */
    token currentToken = Peer();
    /** 获取当前token类型 */
    TokenType type = currentToken.m_ttype;
    /** 检查 */
    if (type == expect){
        return true;
    }
    /** 不是就返回false */
    return false;
}

/** 构造AST解析树
 * 需要parser已经带有tokens, 以及调试系统
 * 解析器会在构造AST树的过程中进行语法分析
 */
void SltParser::ConstructAstMemory(){
    /** 检查调试系统是否存在 */
    if (m_pDebugSystem != nullptr){
        /** 输出日志 */
        m_pDebugSystem->DebugSystemConsoleWrite(
            "SltParser/ConstructAst",
            "正在构造AST树",
            DebugSystemKind::DEBUG_SYSTEM_DEBUG
        );
    }
    /** 构造AST树 */
    m_pAst = new Ast(nullptr, m_pDebugSystem);
}

/** 构建Ast树(注意这里不是Ast类，是根节点构架完后给Ast类赋值) 
 * 这里单纯构建语法树+语法报错，不进行真实计算
*/
void SltParser::ConstructAst(){
    /** 先判断当的Ast块内存是否存在 */
    assert(m_pAst && "ConstructAst: m_pAst memory failed, nullptr");
    /** 确认环境正常后，开始解析语法 */
    /** 先创建根语句块 */
    ProgramStmt* programStmt = m_pAst->Alloc<ProgramStmt>(); 
    
}

/** 返回Parser的表达式 */
Express* SltParser::ParserExpr(){
    return new NumberExpr();
};
/** If语句构造语法 */
Statement* SltParser::ParserIfStatement(){
    /** 匹配并吃掉IF的Token */
    Match(TokenType::If);
    /** 匹配并吃掉左括号 */
    Match(TokenType::LParen);
    /** 获得If的条件表达式 */
    Express* condition = ParserExpr();
    /** 匹配并吃掉右括号 */
    Match(TokenType::RParen);
    /** 获得If的条件体 */
    Statement* body = ParserStatement();
    /** 检查Else分支 */
    Statement* elseBody = nullptr;
    /** 检查Else分支是否存在 */
    if (Check(TokenType::Else)){
        /** 存在吃掉Else分支 */
        Match(TokenType::Else);
        elseBody = ParserStatement();
    }
    /** 能够匹配返回则分配If语句内存 */
    return m_pAst->Alloc<IfStmt>(condition, body, elseBody);
    
}
/** For循环语句构造语法 */
Statement* SltParser::ParserForStatement(){
    /** 匹配并吃掉For语句的For */
    Match(TokenType::For);
    /** 匹配并吃掉左括号 */
    Match(TokenType::LParen);
    /** 初始化循环体初始语句 */
    Statement* initStmt = nullptr;
    /** 检查循环体是否存在初始语句 */
    if (!Check(TokenType::Semicolon)){
        /** 存在条件则解析语句 */
        initStmt = ParserStatement();
    }
    /** 匹配分号，继续检测循环条件 */
    Match(TokenType::Semicolon);
    Express* loopCondition = nullptr;
    /** 检查是否存在循环条件 */
    if (!Check(TokenType::Semicolon)){
        /** 存在循环条件则解析循环条件 */
        loopCondition = ParserExpr();
    }
    /** 匹配分号，继续检查增量表达式 */
    Match(TokenType::Semicolon);
    Express* increment = nullptr;
    /** 检查是否存在增量表达式 */
    if (!Check(TokenType::Semicolon)){
        /** 存在则解析增量表达式 */
        increment = ParserExpr();
    }
    /** 匹配分号，后续检查循环体 */
    Match(TokenType::Semicolon);
    /** 循环体解析 */
    Statement* loopBody = ParserStatement();
    /** 如果到这里没有语法报错则分配内存 */
    return m_pAst->Alloc<ForStmt>(initStmt, loopCondition, increment, loopBody);
}
/** While循环语句构造语法 */
Statement* SltParser::ParserWhileStatement(){
    /** 匹配并吃掉While语句的While */
    Match(TokenType::While);
    /** 匹配并吃掉左括号 */
    Match(TokenType::LParen);
    return new ReturnStmt(new NumberExpr());
}
/** Return语句构造语法 */
Statement* SltParser::ParserReturnStatement(){
    return new ReturnStmt(new NumberExpr());
}
/** 局部语句构造语法 */
Statement* SltParser::ParserBlockStatement(){
    return new ReturnStmt(new NumberExpr());
}
/** 变量声明构造语法 */
Statement* SltParser::ParserVarDeclaredStatement(){
    return new ReturnStmt(new NumberExpr());
}
/** 表达式语句构造语法 */
Statement* SltParser::ParserExprStatement(){
    return new ReturnStmt(new NumberExpr());
}

/** 返回当前Token对应的语句(递归下降) */
Statement* SltParser::ParserStatement(){
    /** 按照语句顺序执行下降检查 */
    /** If语句检查 */
    if (Check(TokenType::If)){
        return ParserIfStatement();
    }
    /** For语句检查 */
    else if (Check(TokenType::For)){
        return ParserForStatement();
    }
    /** While语句检查 */
    else if (Check(TokenType::While)){
        return ParserWhileStatement();
    }
    /** Return 语句检查 */
    else if (Check(TokenType::Return)){
        return ParserReturnStatement();
    }
    /** 变量声明语句检查(后面需要换成符号表检查，这里就先检查内置类型) */
    else if (Check(TokenType::KindNumber) || Check(TokenType::KindString)){
        return ParserVarDeclaredStatement();
    }
    /** 局部语句块语句检查 */
    else if (Check(TokenType::LCurlyBracket)){
        return ParserBlockStatement();
    }
    /** 其余语句全部归于表达式类型 */
    else {
        return ParserExprStatement();
    }
}

/** 带初始tokens的构造 */
SltParser::SltParser(std::vector<token> tokens){
    /** 将tokens置入内置数组 */
    m_vtokens = tokens;
}
/** 带初始tokens与调试系统的构造 */
SltParser::SltParser(std::vector<token> tokens, SltDebugSystem* debugSystem){
    /** 将tokens置入内置数组 */
    m_vtokens = tokens;
    /** 将调试系统注入到语法解析器 */
    m_pDebugSystem = debugSystem;
    /** 重置Token读取指针位置 */
    m_pParserPos.m_sOffset = 0;
    /** 构建AST树的内存管理器 */
    ConstructAstMemory();
    /** 构建完整的AST树 */
    ConstructAst();
}

/** SltParser析构函数 */
SltParser::~SltParser(){
    /** 检查调试系统是否正常 */
    if (m_pDebugSystem != nullptr){
        /** 正常则输出日志 */
        m_pDebugSystem->DebugSystemConsoleWrite(
            "SltParser",
            "语法解析器销毁",
            DebugSystemKind::DEBUG_SYSTEM_DEBUG
        );
    }
    /** 删除内置Ast树 */
    delete m_pAst;
}