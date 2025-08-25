#include "containers/vector.h"
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <stdlib.h>
#include <stdarg.h>

#define MAX_NEG_POS (int64_t)0xffffffffffffffff
#define MIN_NEG_POS (int64_t)0x8000000000000000

struct vector
{
    void* data;
    uint64_t msize; //Member size
    uint64_t size;
    uint64_t capacity;
    int info; //STATIC | DYNAMIC : LIT | PTR
    // It's not posible to change them at runtime
    // Reason: Safety, mentally
    //               src, dst
    void (*elmcpy)(void*, void*);
    int (*elmcmp)(void*, void*);
    //Not necessary
    void* (*elmnew)(); //Constructor
    void (*elmdel)(void*); //Destructor
};

// Some common functions
static inline int64_t vector_real_pos ( Vector* vec, int64_t pos )
{
    int64_t size = (int64_t)vec->size;
    if ( size <= pos || pos < -size )
    {
        return VECTOR_NOT_FOUND;
    }
    if ( MIN_NEG_POS <= pos && pos <= MAX_NEG_POS )
    {
        pos = size + pos;
    }
    return pos;
}

// NOTE: length is always 1, but if this function is expose on the API,
// the if for _vector_resize must be changed
static inline int64_t vector_make_hole ( Vector* vec, int64_t pos, uint64_t length )
{
    int64_t real_pos = vector_real_pos(vec, pos);
    if ( real_pos == VECTOR_NOT_FOUND )
    {
        return VECTOR_NOT_FOUND;
    }
    if ( vec->size == vec->capacity )
    {
        _vector_reserve(vec, vec->capacity * 2);
    }
    uint8_t* data = (uint8_t*)vec->data;
    uint64_t msize = vec->msize;
    if (pos < 0)
    {
        pos = real_pos + 1;
    }
    //01234    012345
    //***** -> +***** (insert  0)
    //***** -> **+*** (insert  2)
    //***** -> ****+* (insert  4)
    //***** -> *****+ (insert -1)
    //***** -> *+**** (insert -5)
    memmove(data + (((uint64_t)pos + 1) * msize), data + ((uint64_t)pos * msize), (vec->size - (uint64_t)pos) * msize);
    vec->size += length;
    return pos;
}

static inline void vector_bare_set ( Vector* vec, int64_t pos, void* what )
{
    if ( pos == VECTOR_NOT_FOUND )
    {
        return;
    }
    uint64_t byte_pos = (uint64_t)pos * vec->msize;
    uint8_t* data_pos = (uint8_t*)vec->data + byte_pos;
    if (vec->elmcpy)
    {
        vec->elmcpy(what, data_pos);
        return;
    }
    memcpy(data_pos, what, vec->msize);
}

// TODO: Allow that where is NULL and then the return pointer is part of the array?
// It could be called 'bare_get'
static inline void* vector_bare_at ( Vector* vec, int64_t pos, void* where )
{
    uint64_t msize = vec->msize;
    uint64_t byte_pos = (uint64_t)pos * msize;
    uint8_t* data_pos = (uint8_t*)vec->data + byte_pos;
    if (vec->elmcpy && where)
    {
        vec->elmcpy(data_pos, where);
    }
    else if (where)
    {
        memcpy(where, data_pos, msize);
    }
    else
    {
        return data_pos;
    }
    return where;
}

static inline void vector_bare_clear ( Vector* vec )
{
    if (vec->elmdel)
    {
        _vector_visit(vec, vec->elmdel);
    }
}

uint64_t _vector_size ( Vector* vec ) { return vec->size; }
uint64_t _vector_capacity ( Vector* vec ) { return vec->capacity; }
void* _vector_data ( Vector* vec ) { return vec->data; }

Vector* _vector_alloc ( struct vector_config config )
{
    Vector* result = malloc(sizeof(Vector));
    if (!result)
    {
        perror("vector_alloc");
        return NULL;
    }
    *result = (Vector){0};
    result->msize = config.msize;
    if (config.init_size && config.init_data)
    {
        result->capacity = config.init_size > config.init_cap? config.init_size : config.init_cap;
        if ( VECTOR_MAX_CAPACITY < result->capacity )
        {
            result->capacity = 16;
        }
        result->size = result->capacity;
        result->data = malloc( result->capacity * result->msize );
        if (!result->data)
        {
            perror("vector_alloc::data");
            return NULL;
        }
        memcpy(result->data, config.init_data, result->capacity * result->msize);
    }
    else
    {
        result->capacity = config.init_cap;
        if ( config.init_cap == 0 || VECTOR_MAX_CAPACITY < config.init_cap )
        {
            result->capacity = 16;
        }
        result->data = malloc( result->capacity * result->msize );
        if (!result->data)
        {
            perror("vector_alloc::data");
            return NULL;
        }
    }
    result->elmcpy = config.elmcpy;
    result->elmcmp = config.elmcmp;
    // If elmnew and elmdel aren't malloc and free, then it's a static array or inmutable.
    //result->elmnew = config.elmnew; //malloc
    result->elmdel = config.elmdel; //free
    return result;
}

bool _vector_empty ( Vector* vec )
{
    return !vec->size;
}

void* _vector_at ( Vector* vec, int64_t pos, void* where )
{
    pos = vector_real_pos(vec, pos);
    if ( pos == VECTOR_NOT_FOUND )
    {
        //memset(where, 0, msize);
        return NULL;
    }
    return vector_bare_at(vec, pos, where);
}

void _vector_clear ( Vector* vec )
{
    vector_bare_clear(vec);
    vec->size = 0;
}

void _vector_erase ( Vector* vec, int64_t pos )
{
    uint64_t msize = vec->msize;
    pos = vector_real_pos(vec, pos);
    if ( pos == VECTOR_NOT_FOUND )
    {
        return;
    }
    vec->size--;
    for( uint64_t i = (uint64_t)pos; i < vec->size; i++ )
    {
        uint8_t* data_pos = (uint8_t*)vec->data + i * msize;
        if (vec->elmcpy)
        {
            vec->elmcpy(data_pos, data_pos + msize);
        }
        else
        {
            memcpy(data_pos, data_pos + msize, msize);
        }
    }
}

void _vector_free ( Vector* vec )
{
    vector_bare_clear(vec);
    free(vec->data);
    vec->data = NULL;
    free(vec);
}

void _vector_insert ( Vector* vec, int64_t pos, void* what )
{
    pos = vector_make_hole(vec, pos, 1);
    vector_bare_set(vec, pos, what);
}

void _vector_set ( Vector* vec, int64_t pos, void* what )
{
    pos = vector_real_pos(vec, pos);
    vector_bare_set(vec, pos, what);
}

void* _vector_first ( Vector* vec, void* where )
{
    if ( !vec->size )
    {
        return NULL;
    }
    return vector_bare_at(vec, 0, where);
}

void* _vector_last ( Vector* vec, void* where )
{
    if ( !vec->size )
    {
        return NULL;
    }
    return vector_bare_at(vec, (int64_t)vec->size - 1, where);
}

void* _vector_pop_back ( Vector* vec, void* where )
{
    if (!where)
        return where;
    where = _vector_last(vec, where);
    vec->size--;
    return where;
}

void _vector_push_back ( Vector* vec, void* what )
{
    if ( vec->size == vec->capacity )
    {
        _vector_reserve(vec, vec->capacity * 2);
    }
    vector_bare_set(vec, (int64_t)vec->size, what);
    vec->size++;
}

void _vector_reserve ( Vector* vec, uint64_t n )
{
    if ( n <= vec->capacity )
    {
        return;
    }
    vec->data = realloc(vec->data, n * vec->msize);
    vec->capacity = n;
}

void _vector_resize ( Vector* vec, uint64_t n )
{
    uint64_t old_size = vec->size;
    if ( old_size == n )
        return;
    vec->size = n;
    /*
    if ( n < old_size )
    {
        if ( vec->elmdel )
        {
            size_t msize = vec->msize;
            uint8_t* data = (uint8_t*)vec->data + (n * msize);
            for( size_t i = n; i < old_size; i++ )
            {
                vec->elmdel(data);
                data += msize;
            }
        }
        return;
    }
    */
    _vector_reserve(vec, n);
    /*
    size_t msize = vec->msize;
    uint8_t* data = (uint8_t*)vec->data + (old_size * msize);
    void* new_elm;
    for( size_t i = old_size; i < n; i++ )
    {
        new_elm = vec->elmnew();
        vec->elmcpy(new_elm, data);
        data += msize;
    }
    */
}

void _vector_visit ( Vector* vec, Consumer callback )
{
    uint8_t* data = (uint8_t*)vec->data;
    uint64_t size = vec->size;
    uint64_t msize = vec->msize;
    for( uint64_t i = 0; i < size; i++ )
    {
        callback(data);
        data += msize;
    }
}

void _vector_foreach ( Vector* vec, Consumer callback )
{
    uint8_t* data = (uint8_t*)vec->data;
    uint64_t size = vec->size;
    uint64_t msize = vec->msize;
    for( uint64_t i = 0; i < size; i++ )
    {
        callback(data);
        data += msize;
    }
}

int64_t vector_index_of_default ( Vector* vec, void* what )
{
    uint8_t* data = (uint8_t*)vec->data;
    int64_t size = (int64_t)vec->size;
    uint64_t msize = vec->msize;
    for( int64_t i = 0; i < size; i++ )
    {
        if ( memcmp(data, what, vec->msize) == 0 )
        {
            return i;
        }
        data += msize;
    }
    return VECTOR_NOT_FOUND;
}

int64_t _vector_index_of ( Vector* vec, void* what )
{
    if (!vec->elmcmp) return vector_index_of_default(vec, what);
    uint8_t* data = (uint8_t*)vec->data;
    int64_t size = (int64_t)vec->size;
    uint64_t msize = vec->msize;
    for( int64_t i = 0; i < size; i++ )
    {
        if ( vec->elmcmp(data, what) == 0 )
        {
            return i;
        }
        data += msize;
    }
    return VECTOR_NOT_FOUND;
}

void* vector_find_default ( Vector* vec, void* what, void* found )
{
    uint8_t* data = (uint8_t*)vec->data;
    uint64_t size = vec->size;
    uint64_t msize = vec->msize;
    for( uint64_t i = 0; i < size; i++ )
    {
        if ( vec->elmcmp(data, what) == 0 )
        {
            memcpy(data, found, msize);
            break;
        }
        data += msize;
    }
    return found;
}

void* _vector_find ( Vector* vec, void* what, void* found )
{
    if (!vec->elmcmp)
        return NULL;
    if (!vec->elmcpy)
        return vector_find_default(vec, what, found);
    uint8_t* data = (uint8_t*)vec->data;
    uint64_t size = vec->size;
    uint64_t msize = vec->msize;
    for( uint64_t i = 0; i < size; i++ )
    {
        if ( vec->elmcmp(data, what) == 0 )
        {
            vec->elmcpy(data, found);
            break;
        }
        data += msize;
    }
    return found;
}
