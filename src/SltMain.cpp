#include<iostream>
/** SLT系统调试区，以后会作为主启动exe的主代码
 * 后续可能会加上SLT的DI容器I
 */
#include <debugSystem/debugSystem.h>
#include <objectPtr/ObjectPtr.h>
#include <lexer/lexer.h>
#include <parser/Parser.h>
#include <utils/lexerUtil/LexerUtil.h>
#include <SltStream/SltStream.h>
#include <lib/sltMap/SltMap.h>
#include <sltArena/SltArena.h>

int main() {
    SltDebugSystem* pDebugSystem = SltDebugSystem::GetInstance();
    pDebugSystem->SetDebugSystemLogWriteEnable(false);
    SltLexer* lexer = new SltLexer(SltDebugSystem::GetInstance());
    /** 测试 lexer，给定源码 */
    lexer->SetAnalysisText(
        SltStream::MakeFormatString(
            "num UseNumA = 10;",
            "num UseNumB = -20;",
            "for(int i = 0; i <= 10; i++){ express.look(); continue; }",
            "num UseNumC = UseNumA + UseNumB;" 
        )
    );
    std::vector<token> tokens = lexer->GetLexerTokenVector();
    /** 测试tokens的输出 */
    pDebugSystem->DebugSystemConsoleWrite(
        "主程序",
        SltStream::MakeFormatString(
            "\n",
            LexerUtil::TokenVectorString(tokens)
        ),
        
        DebugSystemKind::DEBUG_SYSTEM_DEBUG
    );
    /** 将输入传送给SltParser用于解析语法 */
    SltParser* parser = new SltParser(tokens, pDebugSystem);
    /** 测试映射 */
    // SltMap<int, int>* sltMap = new SltMap<int, int>{
    //     {10, 5},
    //     {11, 4},
    //     {10, 6}
    // };
    // auto result = sltMap->Find(11);
    // size_t index = sltMap->FindKeyIndex(10);
    // sltMap->Delete(11);
    // sltMap->CheckExist(11);
    // std::cout << result.value_or(0);
    /** 系统暂停 */
    pDebugSystem->DebugSystemConsolePauseRun();

    // /** 测试一下内存分配工具 */
    // SltArena* arena = new SltArena();
    // void* ptr1 = arena->AllocateAlign(100, alignof(int)); 
    // void* ptr2 = arena->AllocateAlign(100, alignof(long long int)); 
    // void* ptr3 = arena->AllocateAlign(100, alignof(char*)); 
    // void* ptr4 = arena->AllocateAlign(1000, alignof(double));
    // /** 调试内存分配工具超区块大小 */
    // for (int i = 0; i < 10; ++i) {
    //     void* ptr = arena->AllocateAlign(444444, alignof(int));
    //     pDebugSystem->DebugSystemConsoleWrite(
    //         "SltArena测试",
    //         SltStream::MakeFormatString(
    //             "正在分配第 ", i, " 个内存区域: ",
    //             "Allocated memory at: ", ptr
    //         ),
    //         DebugSystemKind::DEBUG_SYSTEM_DEBUG
    //     );
    // }
    // arena->Reset();
    // void* ptr5 = arena->AllocateAlign(100, alignof(int)); 
    // void* ptr6 = arena->AllocateAlign(100, alignof(long long int));

    /** 销毁切词器与语法解析器 */
    delete lexer;
    delete parser;

    /** 测试区 */
    pDebugSystem->DebugSystemDestroy();
    system("pause");
    return EXIT_SUCCESS;
}