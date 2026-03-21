#include <unistd.h> // Para sbrk
#include "../include/mm_malloc.h"

// Inicio de la lista enlazada del heap
void *base = NULL;

void *my_malloc(size_t size) {
    // TODO: Implementar First-Fit o Best-Fit
    // 1. Verificar si hay un bloque libre del tamaño adecuado.
    // 2. Si no, pedir espacio al OS con sbrk().
    if(size == 0)
    {
        return NULL;
    }
    //Alineación a 8 bytes
    size_t adjustment = (size + 7) & ~7;
    //Para no perder el inicio
    block_meta *actual = base;
    block_meta *last = actual;

    if(base != NULL)
    {
        //Recorre la lista enlazada
        while(actual != NULL)
        {
            //Si el bloque está libre y tiene el tamaño adecuado
            if(actual->free == 1 && actual->size >= adjustment)
            {
                actual->free = 0;
                //Número mágico cuando el bloque está ocupado
                actual->magic = 0x12345678;
                //Si tiene el tamaño adecuado para dividirlo en dos (con al menos 8 bytes para el otro bloque)
                if(actual->size > (adjustment + META_SIZE + 8))
                {
                    //Tamaño del bloque nuevo 
                    size_t new_size = actual->size - (adjustment + META_SIZE);
                    char *direction = (char*)actual;
                    //Guardar el tamaño del bloque actual
                    actual->size = adjustment;
                    //Crear el nuevo bloque y asignarle sus valores (libre, su nuevo tamaño, su nuevo puntero a la siguiente posición)
                    block_meta *part = (block_meta*)(direction + META_SIZE + adjustment);
                    part->free = 1;
                    part->magic = 0x12345678;
                    part->size = new_size;

                    void *ptr_aux = actual->next;
                    part->next = ptr_aux;
                    actual->next = part;
                }
                //Retorna los datos del usuario
                return actual + 1;
            }
            //Guarda la última posición
            last = actual;
            actual = actual->next;
        }
    }
    //Si base es igual a NULL o no se encuentra un bloque libre con el tamaño deseado
    actual = sbrk(adjustment + META_SIZE);
    //Si ocurre un error devuelve NULL
    if(actual == (void*)-1)
    {
        return NULL;
    }
    actual->free = 0;
    actual->magic = 0x12345678;
    actual->size = adjustment;
    actual->next = NULL;
    //Si es el primer elemento 
    if(base == NULL)
    {
        base = actual;
        return base + 1;
    }
    //Si ya habían elementos en la lista
    if(last != NULL)
    {
        last->next = actual;
    }
    return actual + 1; 
}

void my_free(void *ptr) {
    // TODO: Marcar el bloque como libre.
    // TODO: Fusionar bloques adyacentes (Coalescing).
}

void *my_calloc(size_t nmemb, size_t size) {
    // TODO: Usar my_malloc y luego memset a 0.
}

void *my_realloc(void *ptr, size_t size) {
    // TODO: Redimensionar el bloque o moverlo a uno nuevo.
}
