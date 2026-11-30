/** C++自带库导入 */
#include <string>
/** Slt自定义库的实现 */
#include <token/Token.h>
/** TokenUtil的具体实现 */
#include <utils/tokenUtil/TokenUtil.h>

/** 将 TokenType 转化为可输出的字符串*/
std::string TokenUtil::MakeTokenString(TokenType type){
    /** switch转化  */
    switch(type){
        case TokenType::Number:
            return "Number";
        case TokenType::String:
            return "String";
        case TokenType::KindNumber:
            return "KindNumber";
        case TokenType::Class:
            return "Class";
        case TokenType::Ident:
            return "Ident";
        case TokenType::If:
            return "If";
        case TokenType::Else:
            return "Else";
        case TokenType::Slash:
            return "Slash";
        case TokenType::Inc:
            return "Inc";
        case TokenType::Dec:
            return "Dec";
        case TokenType::Assign:
            return "Assign";
        case TokenType::Lt:
            return "Lt";
        case TokenType::Gt:
            return "Gt";
        case TokenType::Percent:
            return "Percent";
        case TokenType::Bang:
            return "Bang";
        case TokenType::Amp:
            return "Amp";
        case TokenType::Pipe:
            return "Pipe";
        case TokenType::Caret:
            return "Caret";
        case TokenType::Tilde:
            return "Tilde";
        case TokenType::Comma:
            return "Comma";
        case TokenType::Dot:
            return "Dot";
        case TokenType::Colon:
            return "Colon";
        case TokenType::Question:
            return "Question";
        case TokenType::Equal:
            return "Equal";
        case TokenType::NEqual:
            return "NEqual";
        case TokenType::LE:
            return "LE";
        case TokenType::GE:
            return "GE";
        case TokenType::Amp_Amp:
            return "Amp_Amp";
        case TokenType::Pipe_Pipe:
            return "Pipe_Pipe";
        case TokenType::Plus_Eq:
            return "Plus_Eq";
        case TokenType::Minus_Eq:
            return "Minus_Eq";
        case TokenType::Star_Eq:
            return "Star_Eq";
        case TokenType::Slash_Eq:
            return "Slash_Eq";
        case TokenType::Percent_Eq:
            return "Percent_Eq";
        case TokenType::Amp_Eq:
            return "Amp_Eq";
        case TokenType::Pipe_Eq:
            return "Pipe_Eq";
        case TokenType::Caret_Eq:
            return "Caret_Eq";
        case TokenType::LShift:
            return "LShift";
        case TokenType::RShift:
            return "RShift";
        case TokenType::Eof:
            return "Eof";
        default:
            return "Unknown";
    }
}