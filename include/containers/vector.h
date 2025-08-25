#ifndef __VECTOR_H__
#define __VECTOR_H__

// Design using this trick: https://danielchasehooper.com/posts/typechecked-generic-c-data-structures/

/*
 * All functions have two ways of using, by a macro o using the actual function.
 * Functions are declare with a preceding underscore (_function_name),
 * Macros don't follow that, because they are made to check types or write cleaner code.
 * All the core functions work using pointers to the data, that's way there are alternatives
 * such as function_lit and function_lit_alt.
 * - function: Use a pointer
 * - function_lit: Use a literal
 * - function_lit_alt: Use a literal (alternative way)
 * In some contexts to pass literals are easier with the alternative way, or it can be the only way to pass literals.
 * */

#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>
#include "utils/functions.h"
#include "utils/macro_tricks.h"

#define VECTOR_MAX_CAPACITY (int64_t)0x7fffffffffffffff
#define VECTOR_NOT_FOUND    (int64_t)0xffffffffffffffff
//#define VECTOR_ALLOC        (1 << 0)

enum VectorOption
{
    VECTOR_RESIZE_NOTHING,
    VECTOR_RESIZE_LITERAL,
    VECTOR_RESIZE_CALLBACK,
    VECTOR_RESIZE_DEFAULT,
    VECTOR_RESIZE_COPY
};

struct vector_config
{
    uint64_t msize;
    uint64_t init_cap;
    uint64_t init_size; // Auto initialize using VECTOR_INIT
    void* init_data;    // Auto initialize using VECTOR_INIT
    void (*elmrpl)(void*, void*); //Replace/Swap?
    void (*elmcpy)(void*, void*); //Copy
    int (*elmcmp)(void*, void*); //Comparator
    void* (*elmnew)(); //Constructor, vector_emplace_back, vector_emplace
    void (*elmdel)(void*); //Destructor
};

struct vector;
typedef struct vector Vector;
//typedef struct vector_config VectorConfig;
#define Vector(type) union { Vector* vec; type* data_t; }
// vector_t or data_t?
#define data_t(vec_t) __typeof__(*(vec_t).data_t)
#define VECTOR_INIT(elm, ...) .init_size = sizeof((__typeof__(elm)[]){elm, ##__VA_ARGS__})/sizeof(elm), .init_data = (__typeof__(elm)[]){elm, ##__VA_ARGS__}

//Methods to access attributes
// With this functions you can access some members of the opaque type Vector (struct vector)

/*
 * Returns the number of elements that is 'holding' of the vector.
 * These held elements can be unitialized.
 * */
uint64_t _vector_size ( Vector* vec );
#define vector_size(vec_t) _vector_size((vec_t).vec)
/*
 * Returns the number of elements that can be 'holding' without resizing.
 * */
uint64_t _vector_capacity ( Vector* vec );
#define vector_capacity(vec_t) _vector_capacity((vec_t).vec)
/*
 * Returns a pointer to all elements. Pointer is cast to the type holding.
 * */
void* _vector_data ( Vector* vec );
#define vector_data(vec_t) (__typeof__((vec_t).data_t))_vector_data((vec_t).vec)

/*
 * Creates a Vector using a struct (struct vector_config) to configure some parameters.
 * You can specify the following members:
 * - msize: This is the size of the type that is holding. (You HAVEN'T to provide this parameter)
 * - init_cap: This is the initial capacity to reserve, if not provide the default is set to 16.
 * - init_size: This is the initial size if you provide the data from it should be copy. (It only used if init_data has value)
 * - init_data: This is the initial data to be copy to the vector storage. (It only used if init_size has value)
 * A bunch of callbacks to be more flexible of what is store in the vector and dealing with ptr store.
 * - elmcpy: Copy
 * - elmcmp: Comparator
 * - elmnew: Constructor
 * - elmdel: Destructor
 * - elmrpl: Replace
 *
 * Examples:
 *  Vector(int) vec0 = vector_alloc(vec0);
 *  Vector(int) vec1 = vector_alloc(vec1, .init_cap = 100);
 *  Vector(int) vec2 = {vector_alloc_t(int)};
 *  Vector* vec = vector_alloc_t(int); // Without type associating, need to use the functions with a preceding underscore.
 *  Vector* _vec = _vector_alloc((struct vector_config){ sizeof(int) });
 * */
Vector* _vector_alloc ( struct vector_config config );
#define vector_alloc(vec_t, ...) (__typeof__(vec_t)){_vector_alloc((struct vector_config){ .msize = sizeof(*(vec_t).data_t), ##__VA_ARGS__ })}
#define vector_alloc_t(type, ...) _vector_alloc((struct vector_config){ .msize = sizeof(type), ##__VA_ARGS__ })

/*
 * Check if vector is empty.
 * It returns true if empty, otherwise false.
 * */
bool _vector_empty ( Vector* vec );
#define vector_empty(vec_t) _vector_empty((vec_t).vec)

/*
 * Get the element that is in the specify position.
 * It returns the pointer use to store the value or NULL if position is not valid.
 * If it use with 2 parameters, the return pointer doesn't belong to the array that holds the elements.
 * If the third parameter is NULL, the return pointer belongs to the array that holds the elements.
 *
 * Examples:
 * int value;
 * vector_at(vec0, 0, &value);
 * int* val = vector_at(vec0, 1); // It can be called with 2 parameters.
 * */
void* _vector_at ( Vector* vec, int64_t pos, void* where );
#define vector_at(...) NFUNC(vector_at, __VA_ARGS__)
#define vector_at2(vec_t, pos) (__typeof__((vec_t).data_t))_vector_at((vec_t).vec, pos, &(__typeof__(*(vec_t).data_t)){0})
#define vector_at3(vec_t, pos, where) (__typeof__((vec_t).data_t))_vector_at((vec_t).vec, pos, (1? (where) : ((vec_t).data_t)))

/*
 * Empty the vector and all elements.
 * If 'elmdel' is specify, it's going to be call for all elements.
 * */
void _vector_clear ( Vector* vec );
#define vector_clear(vec_t) _vector_clear((vec_t).vec)

/*
 * Remove the selected element from the vector.
 * If 'elmdel' is specify, it's going to be call for that element.
 * */
void _vector_erase ( Vector* vec, int64_t pos );
#define vector_erase(vec_t, pos) _vector_erase((vec_t).vec, pos)

/*
 * Free the resources of the vector.
 * If 'elmdel' is specify, it's going to be call for all elements.
 * The vector is set to NULL. Watch out the next calls.
 * */
void _vector_free ( Vector* vec );
#define vector_free(vec_t)      \
do {                            \
    _vector_free((vec_t).vec);  \
    (vec_t).vec = NULL;         \
} while(0)

/*
 * Add an element in the specify position. If the position is positive the rest of the elements are move to the right,
 * but if the position is negative the rest of the elements are move to the left.
 *
 * Examples:
 * // vec = { 1, 2, 3, 4, 5 }
 * int value = 0;
 * vector_insert(vec, 0, &value); //-> 0, 1, 2, 3, 4, 5
 * vector_insert_lit(vec, 4, value); //-> 1, 2, 3, 4, 0, 5
 * //vector_insert_lit(vec, 5, value); // Do nothing, 5 is out of the range of positions of the vector.
 * vector_insert(vec, -1, &value); //-> 1, 2, 3, 4, 5, 0
 * vector_insert_lit_alt(vec, -5, {value}); //-> 1, 0, 2, 3, 4, 5
 * */
void _vector_insert ( Vector* vec, int64_t pos, void* what );
#define vector_insert(vec_t, pos, what) _vector_insert((vec_t).vec, pos, (1? (what) : ((vec_t).data_t)))
#define vector_insert_lit(vec_t, pos, what)     \
do {                                            \
    __typeof__(*(vec_t).data_t) _what = what;   \
    vector_insert((vec_t), pos, &_what);        \
} while(0)
#define vector_insert_lit_alt(vec_t, pos, ...) vector_insert((vec_t), pos, &(__typeof__(*(vec_t).data_t))__VA_ARGS__)

/*
 * Change the value of the selected position.
 *
 * Examples:
 * // vec = { 1, 2, 3, 4, 5 }
 * int value = 0;
 * vector_insert(vec, 0, &value); //-> 0, 2, 3, 4, 5
 * vector_insert_lit(vec, 4, value); //-> 1, 2, 3, 4, 0
 * vector_insert(vec, -1, &value); //-> 1, 2, 3, 4, 0
 * vector_insert_lit_alt(vec, -5, {value}); //-> 0, 2, 3, 4, 5
 * */
void _vector_set ( Vector* vec, int64_t pos, void* what );
#define vector_set(vec_t, pos, what) _vector_set((vec_t).vec, pos, (1? (what) : ((vec_t).data_t)))
#define vector_set_lit(vec_t, pos, what) \
do {                                        \
    __typeof__(*(vec_t).data_t) _what = what; \
    vector_set((vec_t), pos, &_what);      \
} while(0)
#define vector_set_lit_alt(vec_t, pos, ...) vector_set(vec_t, pos, &(__typeof__(*(vec_t).data_t))__VA_ARGS__)

/*
 * Get the element that is in the first position.
 * It returns the pointer use to store the value or NULL if there aren't any values.
 * If it use with 1 parameter, the return pointer doesn't belong to the array that holds the elements.
 * If the second parameter is NULL, the return pointer belongs to the array that holds the elements.
 * 
 * Examples:
 * // vec = { 1, 2, 3, 4, 5 }
 * int value = 0;
 * vector_first(vec, &value); // 1, 2, 3, 4, 5
 * value = *vector_first(vec); // 1, 2, 3, 4, 5
 * */
void* _vector_first ( Vector* vec, void* where );
#define vector_first(...) NFUNC(vector_first, __VA_ARGS__)
#define vector_first1(vec_t) (__typeof__((vec_t).data_t))_vector_first((vec_t).vec, &(__typeof__(*(vec_t).data_t)){0})
#define vector_first2(vec_t, where) (__typeof__((vec_t).data_t))_vector_first((vec_t).vec, (1? (where) : ((vec_t).data_t)))

/*
 * Get the element that is in the last position.
 * It returns the pointer use to store the value or NULL if there aren't any values.
 * If it use with 1 parameter, the return pointer doesn't belong to the array that holds the elements.
 * If the second parameter is NULL, the return pointer belongs to the array that holds the elements.
 * 
 * Examples:
 * // vec = { 1, 2, 3, 4, 5 }
 * int value = 0;
 * vector_last(vec, &value); // 1, 2, 3, 4, 5
 * value = *vector_last(vec); // 1, 2, 3, 4, 5
 * */
void* _vector_last ( Vector* vec, void* where );
#define vector_last(...) NFUNC(vector_last, __VA_ARGS__)
#define vector_last1(vec_t) (__typeof__((vec_t).data_t))_vector_last((vec_t).vec, &(__typeof__(*(vec_t).data_t)){0})
#define vector_last2(vec_t, where) (__typeof__((vec_t).data_t))_vector_last((vec_t).vec, (1? (where) : ((vec_t).data_t)))

/*
 * Extract the last element.
 * It returns the pointer use to store the value or NULL if there aren't any values.
 * If it use with 1 parameter, the return pointer doesn't belong to the array that holds the elements.
 * 
 * Examples:
 * // vec = { 1, 2, 3, 4, 5 }
 * int value = 0;
 * vector_pop_back(vec, &value); // 1, 2, 3, 4
 * int* ptr = vector_pop_back(vec); // 1, 2, 3
 * */
void* _vector_pop_back ( Vector* vec, void* where );
#define vector_pop_back(...) NFUNC(vector_pop_back, __VA_ARGS__)
#define vector_pop_back1(vec_t) (__typeof__((vec_t).data_t))_vector_pop_back((vec_t).vec, &(__typeof__(*(vec_t).data_t)){0})
#define vector_pop_back2(vec_t, where) (__typeof__((vec_t).data_t))_vector_pop_back((vec_t).vec, (1? (where) : ((vec_t).data_t)))

/*
 * Insert an element to last position.
 * 
 * Examples:
 * // vec = { 1, 2, 3, 4, 5 }
 * int value = 0;
 * vector_push_back(vec, &value); // 1, 2, 3, 4, 5, 0
 * vector_push_back_lit(vec, 9); // 1, 2, 3, 4, 5, 0, 9
 * vector_push_back_lit_lat(vec, {8}); // 1, 2, 3, 4, 5, 0, 9, 8
 * */
void _vector_push_back ( Vector* vec, void* what );
#define vector_push_back(vec_t, what) _vector_push_back((vec_t).vec, (1? (what) : ((vec_t).data_t)))
#define vector_push_back_lit(vec_t, ...)            \
do {                                                \
    __typeof__(*(vec_t).data_t) _what = __VA_ARGS__;  \
    vector_push_back((vec_t), &_what);                \
} while(0)
#define vector_push_back_lit_alt(vec_t, ...) vector_push_back(vec_t, (&(__typeof__(*(vec_t).data_t))__VA_ARGS__))

/*
 * Change the capacity of the vector.
 * */
void _vector_reserve ( Vector* vec, uint64_t n );
#define vector_reserve(vec_t, n) _vector_reserve((vec_t).vec, n)

/*
 * Change the size of the vector.
 * If vector grows the new elements are not initialize.
 * */
void _vector_resize ( Vector* vec, uint64_t n );
#define vector_resize(vec_t, n) _vector_resize((vec_t).vec, n)
/*
void _vector_resize_with ( Vector* vec, size_t n, void* what );
#define vector_resize_with(vec_t, n, what) _vector_resize_with((vec_t).vec, n, what)
#define vector_resize_with_lit(vec_t, n, what)  \
do {                                            \
    __typeof__(what) _what = what;              \
    vector_resize_with(vec_t, n, &_what);       \
} while(0)
*/

/*
 * Use the callback on all elements in the vector.
 * */
void _vector_visit ( Vector* vec, Consumer callback );
#define vector_visit(vec_t, callback) _vector_visit((vec_t).vec, (Consumer)(1? (callback) : ((Consumer_t(__typeof__((vec_t).data_t)))NULL)))

/*
 * TODO
 * */
void* _vector_find ( Vector* vec, void* what, void* found );
#define vector_find(...) NFUNC(vector_find, __VA_ARGS__)
#define vector_find2(vec_t, what) (__typeof__((vec_t).data_t))_vector_find((vec_t).vec, (1? (what) : ((vec_t).data_t)), &(__typeof__(*(vec_t).data_t)){0})
#define vector_find3(vec_t, what, found) (__typeof__((vec_t).data_t))_vector_find((vec_t).vec, (1? (what) : ((vec_t).data_t)), (1? (found) : ((vec_t).data_t)))
//#define vector_find_lit(...) NFUNC(vector_find_lit, __VA_ARGS__)
//#define vector_find_lit2(vec_t, what) (__typeof__((vec_t).data_t))_vector_find((vec_t).vec, (1? (&(__typeof__(*(vec_t).data_t)){what}) : ((vec_t).data_t)), &(__typeof__(*(vec_t).data_t)){0})
//#define vector_find_lit3(vec_t, what, found) (__typeof__((vec_t).data_t))_vector_find((vec_t).vec, (1? (&(__typeof__(*(vec_t).data_t)){what}) : ((vec_t).data_t)), (1? (found) : ((vec_t).data_t)))
#define vector_find_lit(vec_t, what, found)     \
do {                                            \
    __typeof__(*(vec_t).data_t) _what = what;   \
    vector_find(vec_t, &_what, found);          \
} while(0)
#define vector_find_lit_alt(vec_t, ...) vector_find(vec_t, (&(__typeof__(*(vec_t).data_t))__VA_ARGS__), &(__typeof__(*(vec_t).data_t)){0})

/*
 * Returns the position of the element otherwise VECTOR_NOT_FOUND.
 *
 * Examples:
 * // vec = { 1, 2, 3, 4, 5 }
 * int value = 3;
 * int64_t pos = 0;
 * pos = vector_index_of(vec, &value);
 * pos = vector_index_of_lit_alt(vec, {value});
 * */
int64_t _vector_index_of ( Vector* vec, void* what ); //-1 -> Not Found
#define vector_index_of(vec_t, what) _vector_index_of((vec_t).vec, (1? (what) : ((vec_t).data_t)))
#define vector_index_of_lit_alt(vec_t, ...) vector_index_of(vec_t, (&(__typeof__(*(vec_t).data_t))__VA_ARGS__))
//NOTE: Only use with typed vectors (aka Vector(type))
#define vector_foreach(...) NFUNC(vector_foreach, __VA_ARGS__)
#define vector_foreach1(vec_t) vector_foreach2(vec_t, iter)
#define vector_foreach2(vec_t, iter) for( struct { __typeof__((vec_t).data_t) value; uint64_t pos; } iter = { vector_data(vec_t), 0 }; iter.pos < vector_size(vec_t); (++iter.pos), ++iter.value )

#define vector_elmcpy(type, name)   \
void name ( void* src, void* dst )  \
{                                   \
    memcpy(dst, src, sizeof(type)); \
}

#define vector_elmdel(type, name)   \
void name ( type* value )           \
{                                   \
    free(*value);                   \
}

#ifdef VECTOR_TYPEDEFS
typedef Vector(char) VectorChar;
typedef Vector(short) VectorShort;
typedef Vector(int) VectorInt;
typedef Vector(long) VectorLong;
typedef Vector(unsigned char) VectorUChar;
typedef Vector(unsigned short) VectorUShort;
typedef Vector(unsigned int) VectorUInt;
typedef Vector(unsigned long) VectorULong;
typedef Vector(float) VectorFloat;
typedef Vector(double) VectorDouble;
typedef Vector(int8_t) VectorInt8;
typedef Vector(int16_t) VectorInt16;
typedef Vector(int32_t) VectorInt32;
typedef Vector(int64_t) VectorInt64;
typedef Vector(uint8_t) VectorUInt8;
typedef Vector(uint16_t) VectorUInt16;
typedef Vector(uint32_t) VectorUInt32;
typedef Vector(uint64_t) VectorUInt64;
#endif

#endif/*__VECTOR_H__*/
