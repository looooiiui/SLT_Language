/** 这里是Slt语言的生成树 */
#ifndef SLT_AST_H
#define SLT_AST_H
/** C++标准库导入 */
#include <string>
#include <vector>
/** Slt自定义语言库导入 */
#include <token/Token.h>
#include <debugSystem/DebugSystem.h>
#include <sltArena/SltArena.h>

/** 先弱声明访问器，防止很多乱七八糟的报错 */
struct ExpressVisitor;
struct StmtVisitor;

/** AST的表达式基类结构 */
struct Express{
    /** 默认析构 */
    virtual ~Express() = default;
    /** 用来接收表达式访问器的玩意 */
    virtual void Accept(ExpressVisitor& visiter) = 0;
};
/** AST的语句基类结构 */
struct Statement{
    /** 默认析构函数 */
    virtual ~Statement() = default;
    /** 接收访问器的方法 */
    virtual void Accept(StmtVisitor& visiter) = 0;
};

/** 以下为所有表达式类型的子类，具体的表达式类型
 * 也是AST节点树的节点类型
/** 数字运算(double?int?float?) */
struct NumberExpr: public Express{
    /** 存当前的数字 */
    token Number;
    /** 默认初始化 */
    NumberExpr() = default;
    /** 数字表达式初始化 */
    NumberExpr(token Number);
    /** 数字表达式提供给访问器的东西 */
    void Accept(ExpressVisitor& visiter) override;
};
/** 变量类型表达式，即标识符类型，即引用表达式 */
struct VarientExpr: public Express{
    /** 变量的名字，用于查询变量表 */
    token varientName;
    /** 默认初始化 */
    VarientExpr() = default;
    /** 引用表达式初始化 */
    VarientExpr(token varientName);
    /** 标识符类型提供给访问器的东西 */
    void Accept(ExpressVisitor& visiter) override;
};
/** 一元表达式 */
struct UnaryExpr: public Express{
    /** 当前一元表达的Token */
    token oper;
    /** 一元表达式后面要处理的表达式 */
    Express* express;
    /** 一元表达式初始化 */
    UnaryExpr(
        token oper, 
        Express* express
    );
    /** 操作类型提供给访问器的玩意 */
    void Accept(ExpressVisitor& visiter) override;
};
/** 计算类型表达式(二元表达) */
struct BinaryExpr: public Express{
    /** 这里包含左表达式和右表达式 */
    Express* leftExpress;
    Express* rightExpress;
    /** 操作 */
    token oper;
    /** 二元表达式初始化 */
    BinaryExpr(
        Express* leftExpress, 
        Express* rightExpress, 
        token oper
    );
    /** 操作类型提供给访问器的玩意 */
    void Accept(ExpressVisitor& visiter) override;
};
/** 三元表达式 */
struct TernaryExpr: public Express{
    /** 三元表达式要包含条件，和两个结果 */
    Express* condition;
    /** 条件为真结果 */
    Express* trueResult;
    /** 条件为假结果 */
    Express* falseResult;
    /** 三元表达式初始化 */
    TernaryExpr(
        Express* condition, 
        Express* trueResult, 
        Express* falseResult
    );
    /** 操作类型提供给访问器的玩意 */
    void Accept(ExpressVisitor& visiter) override;
};
/** 函数调用表达式 */
struct FunctionCallExpr: public Express{
    /** 函数调用存函数名字，后续换到对应函数 */
    token functionName;
    /** 函数参数列表 */
    std::vector<Express*> args;
    /** 函数调用表达式初始化 */
    FunctionCallExpr(
        token functionName, 
        std::vector<Express*> args
    );
    /** 操作类型提供给访问器的玩意 */
    void Accept(ExpressVisitor& visiter) override;
};
/** 成员访问表达式 */
struct MemberExpr: public Express{
    /** 访问的类的名字(或者式访问的表达式) */
    Express* object;
    /** 获得成员表达后面的点对应的函数标识符 */
    token member;
    /** 成员访问表达式初始化 */
    MemberExpr(
        Express* object, 
        token member
    );
    /** 操作类型提供给访问器的玩意 */
    void Accept(ExpressVisitor& visiter) override;
};

/** 以下为AST树的语句表达式，用于计算完整的语句 */
/** 表达式语句 */
struct ExpressStmt: public Statement{
    /** 表达式语句,比如赋值，调用等操作 */
    Express* express;
    /** 表达式语句的初始化 */
    ExpressStmt(Express* express);
    /** 声明语句提供给访问器用的方法 */
    void Accept(StmtVisitor& visiter) override;
};
/** 声明语句(这里后续要改成符号表，这里先临时替代一下) */
struct VarDeclaredStmt: public Statement{
    /** 声明语句需要声明类型 + 实际token类型 */
    /** 声明类型 */
    token declaredType;
    /** 声明的类型的名字 */
    token name;
    /** 声明的初始值(可以是一个表达式) */
    Express* init;
    /** 声明语句的初始化 */
    VarDeclaredStmt(
        token declaredType, 
        token name, 
        Express* init
    );
    /** 声明语句提供给访问器用的方法 */
    void Accept(StmtVisitor& visiter) override;
};
/** 分支语句表达式 */
struct IfStmt: public Statement{
    /** 分支条件表达式 */
    Express* condition;
    /** 分支语句体 */
    Statement* body;
    /** Else分支 */
    Statement* elseBody;
    /** 分支语句的初始化 */
    IfStmt(
        Express* condition, 
        Statement* body, 
        Statement* elseBody
    );
    /** 分支表达式提供给访问器的方法 */
    void Accept(StmtVisitor& visiter) override;
};
/** for 循环语句 */
struct ForStmt: public Statement{
    /** 初始条件 */
    Statement* initStmt;
    /** 循环条件 */
    Express* loopCondition;
    /** 结束条件 */
    Express* increment;
    /** 循环体 */
    Statement* loopBody;
    /** for循环语句初始化 */
    ForStmt(
        Statement* initStmt, 
        Express* loopCondition, 
        Express* increment, 
        Statement* loopBody
    );
    /** 分支表达式提供给访问器的方法 */
    void Accept(StmtVisitor& visiter) override; 
};
/** while 循环语句 */
struct WhileStmt: public Statement{
    /** 循环条件 */
    Express* loopCondition;
    /** 循环体 */
    Statement* loopBody;
    /** while循环语句初始化 */
    WhileStmt(
        Express* loopCondition, 
        Statement* loopBody
    );
    /** 分支表达式提供给访问器的方法 */
    void Accept(StmtVisitor& visiter) override; 
};
/** 函数调用返回语句(return) */
struct ReturnStmt: public Statement{
    /** 返回的表达式 */
    Express* returnExpress;
    /** 函数调用返回语句初始化 */
    ReturnStmt(Express* returnExpress);
    /** 分支表达式提供给访问器的方法 */
    void Accept(StmtVisitor& visiter) override; 
};
/** 根节点语句，全局语句 */
struct ProgramStmt: public Statement{
    /** 语句块数组 */
    std::vector<Statement*> blockStmts;
    /** 默认初始化 */
    ProgramStmt() = default;
    /** 根节点语句初始化 */
    ProgramStmt(std::vector<Statement*> blockStmts);
    /** 块语句提供给访问器的方法 */
    void Accept(StmtVisitor& visiter) override;
};
/** 大括号语句块保存 */
struct BlockStmt: public Statement{
    /** 语句块数组 */
    std::vector<Statement*> blockStmts;
    /** 大括号语句初始化 */
    BlockStmt(std::vector<Statement*> blockStmts);
    /** 块语句提供给访问器的方法 */
    void Accept(StmtVisitor& visiter) override;
};

/** AST的表达式访问器 */
struct ExpressVisitor{
    /** 默认虚态析构 */
    virtual ~ExpressVisitor() = default;
    /** 访问数字表达式 */
    virtual void visitNumberExpr(NumberExpr&) = 0;
    /** 访问变量标识符引用表达式 */
    virtual void visitVariableExpr(VarientExpr&) = 0;
    /** 访问一元表达式 */
    virtual void visitUnaryExpr(UnaryExpr&) = 0;
    /** 访问二元表达式 */
    virtual void visitBinaryExpr(BinaryExpr&) = 0;
    /** 访问三元表达式 */
    virtual void visitTernaryExpr(TernaryExpr&) = 0;
    /** 访问函数调用表达式 */
    virtual void visitCallExpr(FunctionCallExpr&) = 0;
    /** 访问成员访问表达式 */
    virtual void visitMemberExpr(MemberExpr&) = 0;
};
/** AST的语句访问器 */
struct StmtVisitor{
    /** 默认虚态析构 */
    virtual ~StmtVisitor() = default;
    /** 访问表达式语句 */
    virtual void visitExprStmt(ExpressStmt&) = 0;
    /** 访问变量声明语句 */
    virtual void visitVarDeclStmt(VarDeclaredStmt&) = 0;
    /** 访问If判断语句 */
    virtual void visitIfStmt(IfStmt&) = 0;
    /** 访问For循环语句 */
    virtual void visitForStmt(ForStmt&) = 0;
    /** 访问While循环语句 */
    virtual void visitWhileStmt(WhileStmt&) = 0;
    /** 访问函数Return语句 */
    virtual void visitReturnStmt(ReturnStmt&) = 0;
    /** 访问全局块语句 */
    virtual void visitProgramStmt(ProgramStmt&) = 0;
    /** 访问局部块语句 */
    virtual void visitBlockStmt(BlockStmt&) = 0;
};

/** AST类不提供构造AST，只负责序列化，返回，统一保存
 * 具体的构造交给语法解析器来做，AST类只负责保存和返回
 */
class Ast{
private:
    /** AST树的根节点 */
    Statement* rootStmt;
    /** Slt语言的调试系统 */
    SltDebugSystem* m_pDebugSystem = nullptr;
    /** Ast树持有的Arena内存管理器 */
    SltArena* m_pSltArena = nullptr;
public:
    /** 默认构造和析构 */
    Ast() = default;
    /** 禁止拷贝防止内存多指向 */
    Ast(const Ast&) = delete;
    /** 禁止浅拷贝 */
    Ast& operator=(const Ast&) = delete;
    ~Ast();
    /** 带根节点的构造 */
    explicit Ast(Statement* root, SltDebugSystem* debugSystem = nullptr);
    /** 获取AST树的根节点 */
    Statement* GetRootStmt() const;
    /** 重置AST内存池 */
    void ResetMemory();
    /** 使用AST树分配节点内存 */
    /** 传同样的参数给Arena */
    template <typename T, typename... Args>
    T* Alloc(Args&&...);
};

/** 内联函数，Ast树分配内存 */
/** 分配流程调用内部的Arena内存 */
/** 使用AST树分配节点内存 */
/** 传同样的参数给Arena */
template <typename T, typename... Args>
inline T* Ast::Alloc(Args&&... args){
    /** 先检查内存分配池是否可用 */
    assert(m_pSltArena && "Ast::Alloc: arena is null, need to initialize first");
    /** 将参数传给内部Arena */
    T* memory = m_pSltArena->Alloc<T>(std::forward<Args>(args)...);
    /** 将内存返回 */
    return memory;
}

#endif