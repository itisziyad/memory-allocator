/******************************************************
 * Copyright Grégory Mounié 2018                      *
 * This code is distributed under the GLPv3+ licence. *
 * Ce code est distribué sous la licence GPLv3+.      *
 ******************************************************/

#include <assert.h>
#include "mem.h"
#include "mem_internals.h"

void* emalloc_small(unsigned long size)
{
    if (arena.chunkpool == NULL){
        unsigned long taille = mem_realloc_small();
        char* addr = (char*) arena.chunkpool;
        for (int i = 0; i < taille/CHUNKSIZE -1; i++){
            *((uint64_t*)addr) = (uint64_t) (addr + CHUNKSIZE);
            addr += CHUNKSIZE;
        }
        *((uint64_t*)addr) = (uint64_t) NULL;
    }

    void* ptr = arena.chunkpool;
    arena.chunkpool = (void*) (*(uint64_t*) arena.chunkpool);
    void* ptr_res = mark_memarea_and_get_user_ptr(CHUNKSIZE,(uint8_t*) ptr, SMALL_KIND);
    return ptr_res;
}

void efree_small(Alloc a) {
    void* old_chunkpool = arena.chunkpool;
    arena.chunkpool = (void*) a.ptr;
    *((uint64_t*) a.ptr) = (uint64_t ) old_chunkpool;
}
