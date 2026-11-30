/** 这是给token用的工具库，比如token转字符串 */
#ifndef TOKEN_UTIL_H
#define TOKEN_UTIL_H
/** C++自带库导入 */
#include <string>
/** 自定义库导入 */
#include <token/Token.h>


/** Token工具类 */
class TokenUtil{
private:

public:
    /** token类型枚举映射表(enum -> string) */
    static std::string MakeTokenString(TokenType type);

};

#endif