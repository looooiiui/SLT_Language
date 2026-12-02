/** 这里是Slt语言的生成树 */
#ifndef SLT_AST_H
#define SLT_AST_H
/** C++标准库导入 */
#include <string>
#include <vector>
/** Slt自定义语言库导入 */
#include <token/Token.h>
#include <debugSystem/DebugSystem.h>

/** AST的表达式访问器 */
struct ExpressVisitor;
/** AST的语句访问器 */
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
 */
/** 数字运算(double?int?float?) */
struct NumberExpress: public Express{
    /** 里面存的数字 */
    double number;
    /** 数字表达式提供给访问器的东西 */
    void Accept(ExpressVisitor& visiter) override;
};
/** 变量类型表达式，即标识符类型 */
struct VarientExpress: public Express{
    /** 变量的名字，用于查询变量表 */
    std::string varientName;
    /** 标识符类型提供给访问器的东西 */
    void Accept(ExpressVisitor& visiter) override;
};
/** 计算类型表达式 */
struct OperatorExpress: public Express{
    /** 这里包含左表达式和右表达式 */
    Express* leftExpress;
    Express* rightExpress;
    /** 操作 */
    token oper;
    /** 操作类型提供给访问器的玩意 */
    void Accept(ExpressVisitor& visiter) override;
};

/** 以下为AST树的语句表达式，用于计算完整的语句 */
/** 声明语句 */
struct VarDeclaredStmt: public Statement{
    /** 声明语句需要声明类型 + 实际token类型 */
    /** 声明类型 */
    TokenType declaredType;
    /** 声明的类型的名字 */
    std::string name;
    /** 声明的初始值(可以是一个表达式) */
    Express* init;
    /** 声明语句提供给访问器用的方法 */
    void Accept(StmtVisitor& visiter) override;
};
/** 分支语句表达式 */
struct IfStmt: public Statement{
    /** 分支条件表达式 */
    Express* condition;
    /** 分支语句体 */
    Statement* body;
    /** 分支表达式提供给访问器的方法 */
    void Accept(StmtVisitor& visiter) override;
};
/** 大括号语句块保存 */
struct BlockStmt: public Statement{
    /** 语句块数组 */
    std::vector<Statement*> blockStmts;
    /** 块语句提供给访问器的方法 */
    void Accept(StmtVisitor& visiter) override;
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
public:
    /** 默认构造和析构 */
    Ast() = default;
    ~Ast();
    /** 带根节点的构造 */
    explicit Ast(Statement* root, SltDebugSystem* debugSystem = nullptr);
    /** 获取AST树的根节点 */
    Statement* GetRootStmt() const;
};

#endif