/** 这里是Ast的具体实现 */
#include <ast/Ast.h>
#include <sltArena/SltArena.h>

/** 表达式类型的虚函数重写 */
/** 数字类型访问器重写 */
void NumberExpr::Accept(ExpressVisitor& visiter){
    visiter.visitNumberExpr(*this);
}
/** 变量类型标识符引用访问器重写 */
void VarientExpr::Accept(ExpressVisitor& visiter){
    visiter.visitVariableExpr(*this);
}
/** 一元表达式类型访问器重写 */
void UnaryExpr::Accept(ExpressVisitor& visiter){
    visiter.visitUnaryExpr(*this);
}
/** 二元表达式类型访问器重写 */
void BinaryExpr::Accept(ExpressVisitor& visiter){
    visiter.visitBinaryExpr(*this);
}
/** 三元表达式类型访问器重写 */
void TernaryExpr::Accept(ExpressVisitor& visiter){
    visiter.visitTernaryExpr(*this);
}
/** 函数调用表达式类型访问器重写 */
void FunctionCallExpr::Accept(ExpressVisitor& visiter){
    visiter.visitCallExpr(*this);
}
/** 成员访问表达式类型访问器重写 */
void MemberExpr::Accept(ExpressVisitor& visiter){
    visiter.visitMemberExpr(*this);
}
/** 语句类型的虚函数重写 */
/** 表达式语句类型访问器重写 */
void ExpressStmt::Accept(StmtVisitor& visiter){
    visiter.visitExprStmt(*this);
}
/** 声明语句类型访问器型重写 */
void VarDeclaredStmt::Accept(StmtVisitor& visiter){
    visiter.visitVarDeclStmt(*this);
}
/** 分支语句类型访问器重写 */
void IfStmt::Accept(StmtVisitor& visiter){
    visiter.visitIfStmt(*this);
}
/** For循环语句类型访问器重写 */
void ForStmt::Accept(StmtVisitor& visiter){
    visiter.visitForStmt(*this);
}
/** While循环语句类型访问器重写 */
void WhileStmt::Accept(StmtVisitor& visiter){
    visiter.visitWhileStmt(*this);
}
/** 函数调用返回语句类型访问器重写 */
void ReturnStmt::Accept(StmtVisitor& visiter){
    visiter.visitReturnStmt(*this);
}
/** 根语句类型访问器重写 */
void ProgramStmt::Accept(StmtVisitor& visiter){
    visiter.visitProgramStmt(*this);
}
/** 局部语句块类型访问器重写 */
void BlockStmt::Accept(StmtVisitor& visiter){
    visiter.visitBlockStmt(*this);
}

/** 各个表达式的初始化 */
/** 数字表达式的初始化 */
NumberExpr::NumberExpr(
    token Number
): 
    Number(Number){}
/** 引用表达式的初始化 */
VarientExpr::VarientExpr(
    token varientName
): 
    varientName(varientName){}
/** 一元表达式的初始化 */
UnaryExpr::UnaryExpr(
    token oper, 
    Express* express
):
    oper(oper),
    express(express){}

/** 二元表达式的初始化 */
BinaryExpr::BinaryExpr(
    Express* leftExpress, 
    Express* rightExpress, 
    token oper
):
    leftExpress(leftExpress),
    rightExpress(rightExpress),
    oper(oper){}

/** 三元表达式的初始化 */
TernaryExpr::TernaryExpr(
    Express* condition, 
    Express* trueResult, 
    Express* falseResult
):
    condition(condition),
    trueResult(trueResult),
    falseResult(falseResult){}

/** 函数调用表达式的初始化 */
FunctionCallExpr::FunctionCallExpr(
    token functionName,
    std::vector<Express*> args
):
    functionName(functionName),
    args(args){}

/** 成员访问表达式的初始化 */
MemberExpr::MemberExpr(
    Express* object,
    token member
):
    object(object),
    member(member){}

/** 各个语句的初始化 */
/** 表达式语句初始化 */
ExpressStmt::ExpressStmt(
    Express* express
):
    express(express){}

/** 声明语句的初始化 */
VarDeclaredStmt::VarDeclaredStmt(
    token declaredType,
    token name,
    Express* init
):
    declaredType(declaredType),
    name(name),
    init(init){}

/** 分支语句初始化 */
IfStmt::IfStmt(
    Express* condition,
    Statement* body,
    Statement* elseBody
):
    condition(condition),
    body(body),
    elseBody(elseBody){}

/** for循环语句初始化 */
ForStmt::ForStmt(
    Statement* initStmt,
    Express* loopCondition,
    Express* increment,
    Statement* loopBody
):
    initStmt(initStmt),
    loopCondition(loopCondition),
    increment(increment),
    loopBody(loopBody){}

/** while循环语句初始化 */
WhileStmt::WhileStmt(
    Express* loopCondition,
    Statement* loopBody
):
    loopCondition(loopCondition),
    loopBody(loopBody){}

/** 函数调用返回语句初始化 */
ReturnStmt::ReturnStmt(
    Express* returnExpress
):
    returnExpress(returnExpress){}

/** 根语句节点初始化 */
ProgramStmt::ProgramStmt(
    std::vector<Statement*> blockStmts
):
    blockStmts(blockStmts){}

/** 大括号语句初始化 */
BlockStmt::BlockStmt(
    std::vector<Statement*> blockStmts
):
    blockStmts(blockStmts){}

/** 带根节点的AST树构造 */
Ast::Ast(Statement* root, SltDebugSystem* debugSystem) : 
rootStmt(root), m_pDebugSystem(debugSystem) {
    /** 创建内存管理器 */
    m_pSltArena = new SltArena();
}

/** 获得AST树的根节点 */
Statement* Ast::GetRootStmt() const {
    /** 直接返回根节点，目前看起来还不需要什么功能 */
    return rootStmt;
}

/** 重置内置内存池 */
void Ast::ResetMemory(){
    /** 调用Arena的内部重置 */
    m_pSltArena->Reset();
}

/** AST树析构函数 */
Ast::~Ast() {
    /** 检查调试系统是否有用 */
    if (m_pDebugSystem != nullptr) {
        m_pDebugSystem->DebugSystemConsoleWrite(
            "AST树析构函数",
            "AST树析构函数被调用，正在释放AST树的根节点",
            DebugSystemKind::DEBUG_SYSTEM_DEBUG
        );
    }
    /** 释放内存管理器管理的内存 */
    delete m_pSltArena;
}