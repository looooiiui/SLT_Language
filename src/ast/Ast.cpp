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