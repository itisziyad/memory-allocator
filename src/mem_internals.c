/******************************************************
 * Copyright Grégory Mounié 2018-2022                 *
 * This code is distributed under the GLPv3+ licence. *
 * Ce code est distribué sous la licence GPLv3+.      *
 ******************************************************/

#include <sys/mman.h>
#include <assert.h>
#include <stdint.h>
#include "mem.h"
#include "mem_internals.h"

unsigned long knuth_mmix_one_round(unsigned long in)
{
    return in * 6364136223846793005UL % 1442695040888963407UL;
}

[[nodiscard]]
void *mark_memarea_and_get_user_ptr(ssize_t size, uint8_t *ptr,  MemKind k)
{
    unsigned long nombre_magic = knuth_mmix_one_round((unsigned long) ptr);
    uint64_t kind;
    switch (k){
        case SMALL_KIND:
            kind = 0b00UL;
            break;
        case MEDIUM_KIND:
            kind = 0b01UL;
            break;
        case LARGE_KIND:
            kind = 0b10UL;
            break;
        default:
            exit(EXIT_FAILURE);
            
    }   

    nombre_magic = nombre_magic & ~(0b11UL);
    nombre_magic = nombre_magic | kind;
    uint64_t* ptr_64 = (uint64_t*) ptr;
    *ptr_64 = (uint64_t) size;
    *(ptr_64 + 1) = nombre_magic;

    uint64_t* ptr_64_fin = (uint64_t*) (ptr + size);

    *(ptr_64_fin - 2) = nombre_magic;
    *(ptr_64_fin - 1) = (uint64_t) size;

    return ptr_64 + 2;
}

Alloc mark_check_and_get_alloc(void *ptr)
{
    uint64_t* ptr_debut = (uint64_t*) ptr - 2;
    uint64_t taille = *(ptr_debut);

    uint64_t val_magique = *(ptr_debut + 1);
    uint64_t kind_magique = val_magique & (0b11UL);
    MemKind kind;
    switch (kind_magique){
        case 0:
            kind = SMALL_KIND;
            break;
        case 1:
            kind = MEDIUM_KIND;
            break;
        case 2:
            kind = LARGE_KIND;
            break;
        default:
            printf("Error fonction mark_check_and_get_alloc");
            exit(EXIT_FAILURE);
    }


    Alloc a = {ptr_debut, kind, taille};
    uint64_t* ptr_fin = (uint64_t*) ((char*) ptr_debut + taille);
    assert((*(ptr_fin-2) == val_magique));

    // Recalculer la valeur magique
    unsigned long val_magique2 = knuth_mmix_one_round((unsigned long) ptr_debut);
    val_magique2 = val_magique2 & ~(0b11UL);
    val_magique2 = val_magique2 | kind_magique;

    // Check magic value consistency
    assert(val_magique == val_magique2);

    return a;
}


unsigned long
mem_realloc_small() {
    assert(arena.chunkpool == 0);
    unsigned long size = (FIRST_ALLOC_SMALL << arena.small_next_exponant);
    arena.chunkpool = mmap(0,
			   size,
			   PROT_READ | PROT_WRITE | PROT_EXEC,
			   MAP_PRIVATE | MAP_ANONYMOUS,
			   -1,
			   0);
    if (arena.chunkpool == MAP_FAILED)
	handle_fatalError("small realloc");
    arena.small_next_exponant++;
    return size;
}

unsigned long
mem_realloc_medium() {
    uint32_t indice = FIRST_ALLOC_MEDIUM_EXPOSANT + arena.medium_next_exponant;
    assert(arena.TZL[indice] == 0);
    unsigned long size = (FIRST_ALLOC_MEDIUM << arena.medium_next_exponant);
    assert( size == (1UL << indice));
    arena.TZL[indice] = mmap(0,
			     size*2, // twice the size to allign
			     PROT_READ | PROT_WRITE | PROT_EXEC,
			     MAP_PRIVATE | MAP_ANONYMOUS,
			     -1,
			     0);
    if (arena.TZL[indice] == MAP_FAILED)
	handle_fatalError("medium realloc");
    // align allocation to a multiple of the size
    // for buddy algo
    arena.TZL[indice] += (size - (((intptr_t)arena.TZL[indice]) % size));
    arena.medium_next_exponant++;
    return size; // lie on allocation size, but never free
}


// used for test in buddy algo
unsigned int nb_TZL_entries() {
    int nb = 0;
    
    for(int i=0; i < TZL_SIZE; i++)
	if ( arena.TZL[i] )
	    nb ++;

    return nb;
}
