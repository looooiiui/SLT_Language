/** 这里是Slt内存分配器
 * 自定义内存分配器
 */
#ifndef SLT_ARENA_H
#define SLT_ARENA_H
/** 默认内存参数 */
/** 一个区块默认分配 1mb */
#define SLT_ARENA_CHUNK_SIZE 1024 * 1024

/** c++标准库的导入 */
#include <stddef.h>
#include <cstdlib>
#include <assert.h>
#include <stdio.h>
#include <utility>
/** Slt相关语言库的导入 */

/** SltArena的链表结构 */
struct SltArenaChunk {
    /** 当前内存区块尺寸 */
    size_t size;
    /** 下一个节点的指针 */
    SltArenaChunk* next;
    /** 区块内记录当前区块被使用了多少内存 */
    size_t used;
    /** 内存区块首地址 */
    char data[];
};

/** 分配器的主类 */
class SltArena{
private:
    /** 内存区块的数量 */
    size_t m_sChunkNum;
    /** SltArena链表的根节点 */
    SltArenaChunk* m_pRootChunk;
    /** 当前跟踪的区块 */
    SltArenaChunk* m_pCurrentChunk;
    /** 计算当前对齐偏移 */
    size_t CalculatePadOffset(uintptr_t baseAddress, size_t offset, size_t alignment);
    /** 创建新的内存区块 */
    SltArenaChunk* CreateNewChunk(size_t size);
public:
    /** 默认构造，内存分配为动态
     * 分配，可以扩充大小 */
    SltArena();
    ~SltArena();
    /** 分配内存
     * 这里的分配是从内存池中分配内存
     * 如果当前内存池不足以分配，则会新建一个内存区块
     * 并将其加入到链表中
    */
    void* AllocateAlign(size_t size, size_t alignment);
    /** 重置内存池 */
    void Reset();
    /** 构造各种节点, 模板方法构造内存，放入持有的内存池 */
    /** 按照类型，传入参数构造 */
    template <typename T, typename... Args>
    T* Alloc(Args&&...);
};

/** 内敛函数写法，构造内存节点 */
/** 构造各种节点, 模板方法构造内存，放入持有的内存池 */
template <typename T, typename... Args>
/** 按照类型，传入参数构造 */
inline T* SltArena::Alloc(Args&&... args){
    /** 先获取并分配T的内存大小(对齐分配) */
    void* newMemory = AllocateAlign(sizeof(T), alignof(T));
    /** 原地构造对应类型的节点 */
    return new (newMemory) T(std::forward<Args>(args)...);
}

#endif