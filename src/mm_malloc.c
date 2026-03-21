#include <unistd.h> // Para sbrk
#include "../include/mm_malloc.h"
#include <stdint.h> // Para SIZE_MAX
#include <string.h> // Para memset y memcpy

// Inicio de la lista enlazada del heap
void *base = NULL;

void *my_malloc(size_t size) {
    // TODO: Implementar First-Fit o Best-Fit
    // 1. Verificar si hay un bloque libre del tamaño adecuado.
    // 2. Si no, pedir espacio al OS con sbrk().

    //Si el tamaño es 0 no hay que reservar memoria
    if(size == 0) {
        return NULL;
    }
    //Alineación a 8 bytes
    size_t adjustment = (size + 7) & ~7;
    //Para no perder el inicio
    block_meta *actual = (block_meta*)base;
    block_meta *last = actual;

    if(base != NULL) {
        //Recorre la lista enlazada
        while(actual != NULL) {
            //Si el bloque está libre y tiene el tamaño adecuado
            if(actual->free == 1 && actual->size >= adjustment) {
                actual->free = 0;
                //Número mágico cuando el bloque está ocupado
                actual->magic = 0x12345678;
                //Si tiene el tamaño adecuado para dividirlo en dos (con al menos 8 bytes para el otro bloque)
                if(actual->size > (adjustment + META_SIZE + 8)) {
                    //Tamaño del bloque nuevo 
                    size_t new_size = actual->size - (adjustment + META_SIZE);
                    //Se convierte a char* para que la suma sea en bytes
                    char *direction = (char*)actual;
                    //Guardar el tamaño del bloque actual
                    actual->size = adjustment;
                    //Crear el nuevo bloque y asignarle sus valores (libre, su nuevo tamaño, su nuevo puntero a la siguiente posición)
                    //Se ubica la nueva cabecera tras los datos del bloque actual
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
    if(actual == (void*)-1) {
        return NULL;
    }
    actual->free = 0;
    actual->magic = 0x12345678;
    actual->size = adjustment;
    actual->next = NULL;
    //Si es el primer elemento 
    if(base == NULL) {
        base = actual;
        //Retorna la dirección justo después de la cabecera
        //La aritmética de punteros suma sizeof(block_meta) automáticamente
        return base + 1;
    }
    //Si ya habían elementos en la lista
    if(last != NULL) {
        last->next = actual;
    }
    //Retorna los datos del usuario
    return actual + 1; 
}

void my_free(void *ptr) {
    // TODO: Marcar el bloque como libre.
    // TODO: Fusionar bloques adyacentes (Coalescing).

    //Si el puntero es nulo no hay nada que liberar
    if(ptr == NULL) {
        return;
    }

    //Para recuperar la información de la cabecera (del heap)
    //Al restar 1 a un puntero de tipo block_meta*, se retroceden META_SIZE bytes.
    block_meta *actual = (block_meta*)ptr-1;
    //Validación del número mágico
    if(actual->magic != 0x12345678) {
        return;
    }

    //Block_meta auxiliar para no perder la información del bloque actual
    block_meta *aux = actual->next;
    //Nuevo tamaño para el bloque que se libera (por si hay otros bloques libres)
    size_t new_size = actual->size;
    
    //Marcar el bloque como libre
    actual->free = 1;
    actual->magic = 0x12345678;

    //Fusionar bloques (por si hay más de 1 bloque libre)
    //Fusión hacia adelante
    while(aux != NULL && aux->free == 1) {
        new_size += (aux->size + META_SIZE);

        aux->magic = 0;
        aux->size = 0;

        aux = aux->next;
        actual->next = aux;
    }
    actual->size = new_size;

    //Bloque base
    block_meta *prev_block = (block_meta*)base;
        
    //Fusión con el bloque anterior (si está libre)
    while(prev_block != NULL && prev_block->next != actual) {
        //Se guarda el bloque previo del actual
        prev_block = prev_block->next;
    }
    //Si el bloque previo no es nulo y está libre se fusionan
    if(prev_block != NULL && prev_block->next == actual && prev_block->free == 1 && prev_block->magic == 0x12345678)
    {
        prev_block->size += actual->size + META_SIZE;
        actual->magic = 0;
        actual->size = 0;

        prev_block->next = actual->next;
    }
}

void *my_calloc(size_t nmemb, size_t size) {
    // TODO: Usar my_malloc y luego memset a 0.
    //Si el tamaño es 0, no hay que reservar memoria, o 
    //Si hay un desbordamiento al multiplicar nmemb*size, va a dar un error en el valor
    if(size == 0 || nmemb > SIZE_MAX/size) {
        return NULL;
    }
    //Se calcula el tamaño total: nmemb * size;
    size_t total_size = nmemb * size;
    //Se reserva la memoria necesaria
    void *new = my_malloc(total_size);
    //Si my_malloc retorna NULL (falla), se retorna NULL
    if(new == NULL) {
        return NULL;
    }
    //Usa memset a 0 -> llena la memoria con 0
    memset(new, 0, total_size);

    return new;
}

void *my_realloc(void *ptr, size_t size) {
    // TODO: Redimensionar el bloque o moverlo a uno nuevo.

    //Si ptr es NULL se comporta como my_malloc
    if(ptr == NULL) {
        return my_malloc(size);
    }

    //Si ptr no es NULL y el tamaño es cero, se comporta como my_free
    if(size == 0 && ptr != NULL) {
        my_free(ptr);
        return NULL;
    }

    //Recuperar los metadatos
    block_meta *aux = (block_meta*)ptr-1;
    //Valida el número mágico
    if(aux->magic != 0x12345678) {
        return NULL;
    }

    //Alineación a 8 bytes
    size_t adjustment = (size + 7) & ~7;

    //Si el tamaño es menor 
    if(adjustment <= aux->size) {
        //Se calcula el sobrante para dividir el bloque
        size_t new_size = aux->size - adjustment;
        //Si cuenta con el tamaño necesario
        if(new_size >= (META_SIZE + 8)) {
            //Se convierte a char* para que la suma sea en bytes
            char *direction = (char*)aux;
            //Nuevo bloque con el tamaño sobrante
            //Se ubica la nueva cabecera tras los datos del bloque actual
            block_meta *part = (block_meta*)(direction + META_SIZE + adjustment);
            part->free = 1;
            part->magic = 0x12345678;
            part->size = new_size - META_SIZE;

            aux->size = adjustment;

            part->next = aux->next;
            aux->next = part;
        }
        //Se retorna el mismo puntero
        return ptr;
    }

    //Si es mayor, se asigna un bloque nuevo y se copian los datos (memcpy)
    //Se solcita memoria con my_malloc
    void *save = my_malloc(size);
    if(save == NULL) {
        return NULL;
    }
    //Se copian los datos en el bloque nuevo
    memcpy(save, ptr, aux->size);
    //Se libera el bloque viejo
    my_free(ptr);

    return save;
}
