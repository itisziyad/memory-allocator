/******************************************************
 * Copyright Grégory Mounié 2018                      *
 * This code is distributed under the GLPv3+ licence. *
 * Ce code est distribué sous la licence GPLv3+.      *
 ******************************************************/

#include <stdint.h>
#include <assert.h>
#include "mem.h"
#include "mem_internals.h"

unsigned int puiss2(unsigned long size) {
    unsigned int p=0;
    size = size -1; // allocation start in 0
    while(size) {  // get the largest bit
	p++;
	size >>= 1;
    }
    if (size > (1 << p))
	p++;
    return p;
}


void* emalloc_medium(unsigned long size)
{
    assert(size < LARGEALLOC);
    assert(size > SMALLALLOC);
    unsigned long size_marq = size + 32;
    unsigned int indice_TZL = puiss2(size_marq);

    if (!(arena.TZL[indice_TZL] == NULL)){
        void* block = arena.TZL[indice_TZL];
        arena.TZL[indice_TZL] = *((void**)block);
        void* ptr = mark_memarea_and_get_user_ptr((1UL << indice_TZL), block, MEDIUM_KIND);
        return ptr;
    }

    // search for the closest available block
    unsigned long i;
    for (i = indice_TZL + 1; i < (FIRST_ALLOC_MEDIUM_EXPOSANT + arena.medium_next_exponant); i++){
        if (!(arena.TZL[i]==NULL)){
            break;
        }
    }

    
    
    if (i < (FIRST_ALLOC_MEDIUM_EXPOSANT + arena.medium_next_exponant)){
        void* addr_gauche = arena.TZL[i];
        arena.TZL[i] = *((void**)addr_gauche);
        while (i != indice_TZL){

            void* addr_droite = (char*) addr_gauche + ((1UL << (i-1)));
            *((void**)addr_droite) = arena.TZL[i-1];
            arena.TZL[i-1] = addr_droite;

            i-=1;

        }
        void* ptr = mark_memarea_and_get_user_ptr((1UL << indice_TZL), (uint8_t*) addr_gauche, MEDIUM_KIND);
        return ptr;
    }
    else{

        mem_realloc_medium();
        return emalloc_medium(size);
    }

}


void efree_medium(Alloc a) {
    unsigned long taille = a.size;
    unsigned int indice_TZL = puiss2(taille);


    void* ptr = a.ptr;
    void* ptr_compagnon = (void*) ((unsigned long) ptr ^ a.size);

    void** courant = (void**) &arena.TZL[indice_TZL];
    while (*courant != NULL && *courant != ptr_compagnon) {
        courant = (void**) *courant;
    }

    if (*courant == NULL){
        *((void**) a.ptr) = arena.TZL[indice_TZL];
        arena.TZL[indice_TZL] = a.ptr;
    }
    else{
        *courant = *((void**) ptr_compagnon);
        void* merged_ptr = (ptr < ptr_compagnon) ? ptr : ptr_compagnon;
        Alloc new_a = {merged_ptr, MEDIUM_KIND, 2*a.size};
        efree_medium(new_a);
    }
}

