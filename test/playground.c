#include <stdio.h>
#include "stb/stb_ds.h"
#include "containers/vector.h"
#include "tools/testing.h"
#include "utils/defer.h"

typedef struct {
    double a;
    double i;
    double j;
    double k;
} Quaternion;

typedef union {
    struct {
        double a;
        double i;
        double j;
        double k;
    };
    double values[4];
} Quad;

char* start ( int d )
{
    printf("Staring %d\n", d);
    return NULL;
}

void end ( int d )
{
    printf("Ending %d\n", d);
}

typedef struct vector {
    int size;
    void* data;
} Vector;

#define Vector_(type) union { Vector vector; type* payload; }
#define Vector(type) union { Vector* vector; type* payload; }
#define vector_add(vec, data) _vector_add(vec.vector, (1? (data) : (vec.payload)), sizeof(*vec.payload))
void _vector_add ( Vector* vector, void* data, size_t data_size )
{
}

#define new_quad(...) NFUNC(new_quad, ##__VA_ARGS__)

Quad new_quad ( double n )
{
    return (Quad){{n, n, n, n}};
}

Quad new_quad ( double a, double i, double j, double k )
{
    return (Quad){{a, i, j, k}};
}

int main ( SUITE_MAIN_ARGS )
{
    Vector(int) vec_int = {NULL};
    int i = 0;
    vector_add(vec_int, &i);
    vector_add(vec_int, &(int){90});
    printf("%s = %lu\n", _STR(sizeof(Vector_(int))), sizeof(Vector_(int)));
    printf("%s = %lu\n", _STR(sizeof(Vector(int))), sizeof(Vector(int)));
    suite( .options = SUITE_DISCARD )
    {
        test("Test 1")
        {
            printf("Inside %s\n", test_config->name);
        }
    }

    /*
    defer(start(34), end(8))
    {
        printf("HERE\n");
    }
    defer_t(Quad pqt = new_quad(1, 2, 3, 4), pqt.a += 9)
    {
        printf("HERE\n");
    }
    Quad quad;
    quad.a = 0;
    quad.values[2] = 0;
    Vector* ivec = vector_auto(int);
    Vector* qvec = vector_auto(Quaternion);
    vector_push_back(ivec, (int[]){23});
    vector_push_back_lit(qvec, LSTRUCT(Quaternion, 0, 1, 2, 3));
    vector_free(qvec);
    vector_free(ivec);
    printf("%.*s\n", 4, "HERE is the begining");
    printf("Remember that only work with existing arguments %d\n", NARGS(1));
    printf("%d\n", NARGS());
    for(struct { int i; float a; } holder = {0, 90}; holder.i < 1; holder.i++)
    {

    }
    int *array = NULL;
    arrput(array, 2);
    printf("array=%p\n", array);
    arrput(array, 3);
    printf("array=%p\n", array);
    arrput(array, 5);
    printf("array=%p\n", array);
    arrput(array, 5);
    printf("array=%p\n", array);
    arrput(array, 5);
    printf("array=%p\n", array);
    arrput(array, 5);
    printf("array=%p\n", array);
    printf("array.cap=%lu\n", arrcap(array));
    for (int i=0; i < arrlen(array); ++i)
        printf("%d ", array[i]);
    printf("\n");

    Quad* q_arr = NULL;
    arrput(q_arr, ((Quad){{1, 2, 3, 4}}));
    arrfree(array);
    arrfree(q_arr);
    */
    return 0;
}
