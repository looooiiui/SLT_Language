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

/** parser匹配器，用于检查下一个token类型 */
void SltParser::Match(TokenType except){
    /** 获取当前token(不吃，检查token) */
    token currentToken = Peer();
    /** 获取当前token类型 */
    TokenType type = currentToken.m_ttype;
    /** 检查类型,不再检查是否超越数组 */
    if (type != except){
        /** 检查调试系统状态 */
        if (m_pDebugSystem != nullptr){
            /** 输出语法错误 */
            m_pDebugSystem->DebugSystemConsoleWrite(
                "parser/match",
                SltStream::MakeFormatString(
                    "语法错误: 预期匹配类型:",
                    TokenUtil::MakeTokenString(except),
                    " 与 ", 
                    "实际类型:",
                    TokenUtil::MakeTokenString(type),
                    "不符"
                ),
                DebugSystemKind::DEBUG_SYSTEM_ERROR,
                false
            );
        }
        /** 其他系统不退出, 直接return */
        return;
    }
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
}