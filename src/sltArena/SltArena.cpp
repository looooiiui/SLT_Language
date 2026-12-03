/** 这里是SltArena内存分配器的具体实现 */
#include <sltArena/SltArena.h>

/** c++标准库导入 */
#include <stddef.h>
#include <cstdlib>
#include <assert.h>
#include <stdio.h>
#include <utility>
/** Slt相关其他语言库导入 */

/** SltArena 初始化 */
SltArena::SltArena() {
    /** 构建链表根节点 */
    m_pRootChunk = CreateNewChunk(SLT_ARENA_CHUNK_SIZE);
    /** 跟踪区块置为根节点 */
    m_pCurrentChunk = m_pRootChunk;
    /** 初始区块为1 */
    m_sChunkNum = 1;
}

/** SltArena析构函数，需要释放所有内存 */
SltArena::~SltArena() {
    /** 释放所有内存区块 */
    SltArenaChunk* current = m_pRootChunk;
    while (current != nullptr) {
        /** 下一个节点的位置预存 */
        SltArenaChunk* next = current->next;
        /** 释放当前节点的内存 */
        std::free(current);
        current = next;
    }
}

/** 创建新的内存区块 */
SltArenaChunk* SltArena::CreateNewChunk(size_t size) {
    /** 分配新的链表节点，连带数组一起分配了 */
    SltArenaChunk* chunk = (SltArenaChunk*)std::malloc(sizeof(SltArenaChunk) + size);
    /** 检查分配是否成功 */
    assert(chunk && "CreateNewChunk: malloc failed, out of memory!");
    /** 初始化节点 */
    chunk->size = size;
    chunk->next = nullptr;
    chunk->used = 0;
    return chunk;
}

/** 分配内存
 * 这里的分配是从内存池中分配内存
 * 如果当前内存池不足以分配，则会新建一个内存区块
 * 并将其加入到链表中
*/
void* SltArena::AllocateAlign(size_t size, size_t alignment){
    /** 先检查输入size是否合法 */
    if (size == 0) {
        /** size为0返回空指针 */
        return nullptr;
    }
    /** 检查传入的对齐是否是2的幂 */
    if (alignment == 0 || (alignment & (alignment - 1)) != 0) {
        /** 对齐参数不合法 */
        assert(0 && "SltArena::AllocateAlign: alignment must be a power of 2");
        /** 当然其实这里程序已经没了 */
        return nullptr;
    }
    /** 使用真实地址对齐当前偏移 */
    uintptr_t baseAddress;
    /** 计算Pad */
    size_t pad;
    /** 总共应该加上的偏移 */
    size_t realAppendSize;
    /** 新区块建立标识符 */
    bool isNewChunk = true;
    /** 热点缓存命中标识符 */
    bool hitCurrentChunk = false;
    /** 建立零时目标区块与游标区块 */
    SltArenaChunk* targetChunk = nullptr;
    /** 游标区块 */
    SltArenaChunk* cursorChunk = m_pRootChunk;
    /** 区块热点缓存，先检查当前热点是否有空闲内存 */
    if (m_pCurrentChunk != nullptr){
        /** 先对当前cursor单独计算padding和需要空间 */
        /** 使用真实地址对齐当前偏移 */
        baseAddress = reinterpret_cast<uintptr_t>(m_pCurrentChunk->data);
        /** 计算Pad */
        pad = CalculatePadOffset(baseAddress, m_pCurrentChunk->used, alignment);
        /** 总共应该加上的偏移 */
        realAppendSize = size + pad;
        /** 检测当前区块是否有足够的空间 */
        if (m_pCurrentChunk->used + realAppendSize <= m_pCurrentChunk->size) {
            /** 有空间不新建区块，同时命中热点 */
            isNewChunk = false;
            /** 命中热点 */
            hitCurrentChunk = true;
            /** 命中直接将目标节点改为热点节点 */
            targetChunk = m_pCurrentChunk;
        }
    }
    /** 用区块数量和区块大小计算是否超出 */
    /** 实际使用区块，用于检测内存空闲 */
    /** 检查每个区块的空闲空间 */
    /** 当前热点不被命中，执行检查 */
    while (cursorChunk != nullptr && !hitCurrentChunk) {
        /** 先对当前cursor单独计算padding和需要空间 */
        /** 使用真实地址对齐当前偏移 */
        baseAddress = reinterpret_cast<uintptr_t>(cursorChunk->data);
        /** 计算Pad */
        pad = CalculatePadOffset(baseAddress, cursorChunk->used, alignment);
        /** 总共应该加上的偏移 */
        realAppendSize = size + pad;
        /** 检测当前区块是否有足够的空间 */
        if (cursorChunk->used + realAppendSize <= cursorChunk->size) {
            /** 当前游标区块空间足够不新建，使用当前区块 */
            isNewChunk = false;
            /** 目标区块固定 */
            targetChunk = cursorChunk;
            break;
        }
        /** 继续下一个节点的判断 */
        cursorChunk = cursorChunk->next;
    }
    
    /** 重置游标区块 */
    cursorChunk = m_pRootChunk;
    /** 如果没有合适的区块，则新建一个区块 */
    if (isNewChunk){
        /** 没有合适的区块则新建 */
        SltArenaChunk* newChunk = CreateNewChunk(SLT_ARENA_CHUNK_SIZE);
        /** 找到链表末尾指针 */
        while (cursorChunk->next != nullptr) {
            cursorChunk = cursorChunk->next;
        }
        /** 将新区块加入链表 */
        cursorChunk->next = newChunk;
        /** 将当前目标区块指向新区块 */
        targetChunk = newChunk;
        /** 更新区块数量 */
        m_sChunkNum++;
        /** 重新计算当前偏移 */
        /** 使用真实地址对齐当前偏移 */
        baseAddress = reinterpret_cast<uintptr_t>(targetChunk->data);
        /** 计算Pad*/
        pad = CalculatePadOffset(baseAddress, targetChunk->used, alignment);
        /** 总共应该加上的偏移 */
        realAppendSize = size + pad;
    }

    /** 分配内存(首地址分配为对齐后的首地址) */
    char* ptr = targetChunk->data + targetChunk->used + pad;
    /** 更新目标区块使用量 */
    targetChunk->used += realAppendSize;
    /** 将热点区块更新为本次分配的热点区块 */
    m_pCurrentChunk = targetChunk;
    // printf("SltArena::AllocateAlign: baseAddress = %p, currentOffset = %zu, alignment = %zu\n", (void*)baseAddress, targetChunk->used, alignment);
    // printf("SltArena::AllocateAlign: pad = %zu currentChunkSize = %zu chunkNum = %zu\n", pad, targetChunk->size, m_sChunkNum);
    // printf("SltArena::AllocateAlign: realAppendSize = %zu\n", realAppendSize);
    /** 将偏移返回 */
    return (void*)ptr;
}

/** 计算当前对齐偏移 */
size_t SltArena::CalculatePadOffset(uintptr_t baseAddress, size_t offset, size_t alignment) {
    /** 真实首地址 + 内部偏移，得到真实地址 */
    uintptr_t currentAddress = baseAddress + offset;
    /** 计算当前真实地址的对齐偏移 */
    size_t pad = (alignment - (currentAddress % alignment)) % alignment;
    return pad;
}

/** 重置内存池 */
void SltArena::Reset() {
    /** 不释放已有内存，保存内存，重新在老内存上分配 */
    /** 但是需要将所有内存偏移置零 */
    SltArenaChunk* currentChunk = m_pRootChunk;
    while (currentChunk != nullptr){
        /** 将区块偏移置零 */
        currentChunk->used = 0;
        /** 下一个区块 */
        currentChunk = currentChunk->next;
    }

    /** 重置当前区块到第一块 */
    m_pCurrentChunk = m_pRootChunk;
}