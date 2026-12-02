/** 这里是Ast的具体实现 */
#include <ast/Ast.h>

/** 带根节点的AST树构造 */
Ast::Ast(Statement* root, SltDebugSystem* debugSystem) : 
rootStmt(root), m_pDebugSystem(debugSystem) {
    /** 这里还不用写 */
}

/** 获得AST树的根节点 */
Statement* Ast::GetRootStmt() const {
    /** 直接返回根节点，目前看起来还不需要什么功能 */
    return rootStmt;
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
    /** 这里要递归释放AST树的节点
     * 现在还没写，先把Parser构造写完
     */
}