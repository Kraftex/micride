#define CUSTOM_ASSERT_EQUALS Quaternion: assert_equals_quatern

#include "tools/testing.h"
#include "utils/functions.h"
#define VECTOR_TYPEDEFS
#include "containers/vector.h"
#include <stdio.h>

//For Vector<int> tests
int vcmp_int (int* a, int* b);
Vector(int) vec_int;
Vector(int) vec_int_123;
void vint_set_up (void);
void vint_tear_down (void);
void vintprint ( int* value );
void vector_print ( VectorInt vec );
#define vector_print(vec) vector_print(REINTERPRET_CAST(VectorInt)vec)
void vector_inner_free(void* vec);

//For Vector<Quaternion> tests
typedef union {
    struct {
        double a;
        double i;
        double j;
        double k;
    };
    double values[4];
} Quaternion;

typedef struct {
    double x;
    double y;
    double z;
} Point;

Vector(Quaternion) vquater_3;
char* vquater_str (Quaternion quatern);
void vquater_set_up (void);
void vquater_tear_down (void);
int vcmp_quaternion_assert (Quaternion a, Quaternion b);
create_assert_equals(quatern, Quaternion, vquater_str, vcmp_quaternion_assert);
#define for_range(type, var, v_i, v_s, v_e) for( type var = v_i; var < v_e; var += v_s )

int main ( SUITE_MAIN_ARGS )
{
    suite("Testing functionality of containers/vector.h")
    {
        test("Create a vector and destroy it")
        {
            Vector(char) vchar = vector_alloc(vchar);
            assert_nnull(vchar.vec, "A new vector must be not NULL.");
            vector_free(vchar);
        }
        test("Add three elements",
            .set_up = vint_set_up,
            .tear_down = vint_tear_down
        )
        {
            int value = 0;
            vector_push_back(vec_int, &value);
            vector_push_back_lit(vec_int, ++value);
            vector_push_back_lit_alt(vec_int, {++value});
            assert_equals(3UL, vector_size(vec_int), "Size of vector must reflect the added values.");
            assert_array_equals(3, LARRAY(int, 0, 1, 2), vector_data(vec_int), "Vector must contain the following numbers: 0, 1, 2.");
        }
        test("Three elements, accessing using negative numbers",
            .set_up = vint_set_up,
            .tear_down = vint_tear_down
        )
        {
            assert_equals(3, *vector_at(vec_int_123, -1), "Last element should be 3.");
        }
        test("Three elements, checking 'insert' functionality",
            .set_up = vint_set_up,
            .tear_down = vint_tear_down
        )
        {
            int value = 123;
            vector_insert(vec_int_123, 0, &value);
            assert_equals(value, *vector_first(vec_int_123), "First value should be replace.");
            vector_insert(vec_int_123, -1, &value); //This can be sustitute by a push_back
            assert_equals(value, *vector_last(vec_int_123), "Last value should be replace.");
            value = 321;
            vector_insert(vec_int_123, -5, &value);
            vector_insert(vec_int_123, 5, &value);
            assert_array_equals(6, LARRAY(int, 123, 321, 1, 2, 3, 321, 123), vector_data(vec_int_123), "Vector must contain the following numbers: 123, 321, 0, 1, 2, 321, 123.");
        }
        test("Three elements, checking 'at' functionality",
            .set_up = vint_set_up,
            .tear_down = vint_tear_down
        )
        {
            int value;
            vector_at(vec_int_123, 0, &value);
            assert_equals(1, value, "First value should be 1.");
            value = *vector_at(vec_int_123, -1);
            assert_equals(3, value, "Last value should be 3.");
            assert_array_lit_equals(LARRAY(int, 1, 2, 3), vector_data(vec_int_123), "Vector must contain the following numbers: 1, 2, 3.");
        }
        test("Three elements, checking 'index_of' functionality",
            .set_up = vint_set_up,
            .tear_down = vint_tear_down
        )
        {
            int64_t pos;
            int value = 1;
            pos = vector_index_of(vec_int_123, &value);
            assert_equals(0, pos, "Element 1 is in position 0.");
            pos = vector_index_of_lit_alt(vec_int_123, {3});
            assert_equals(2, pos, "Element 3 is in position 2.");
            pos = vector_index_of_lit_alt(vec_int_123, {123});
            assert_equals(VECTOR_NOT_FOUND, pos, "Element 123 hasn't position.");
        }
        test("Popping elements",
            .set_up = vint_set_up,
            .tear_down = vint_tear_down
        )
        {
            int value;
            int* ptr;
            vector_pop_back(vec_int_123, &value);
            assert_equals(3, value, "Last value should be 3.");
            value = *vector_pop_back(vec_int_123);
            assert_equals(2, value, "Middle value should be 2.");
            value = *vector_pop_back(vec_int_123);
            assert_equals(1, value, "First value should be 1.");
            ptr = vector_pop_back(vec_int_123);
            assert_null(ptr, "Pop back should 'pop' NULL, if the vector doesn't hold any elements.");
        }
        test("Removing elements",
            .set_up = vint_set_up,
            .tear_down = vint_tear_down
        )
        {
            vector_erase(vec_int_123, 1);
            assert_array_lit_equals(LARRAY(int, 1, 3), vector_data(vec_int_123), "Vector must contain the following numbers: 1, 3.");
            vector_erase(vec_int_123, 0);
            assert_equals(3, *vector_first(vec_int_123), "The remaining element must be 3.");
            vector_erase(vec_int_123, 0);
            assert_equals(0UL, vector_size(vec_int_123), "All elements erase, then size must be 0.");
        }
        test("Resizing vector",
            .set_up = vint_set_up,
            .tear_down = vint_tear_down
        )
        {
            int* ptr;
            vector_resize(vec_int_123, 0);
            ptr = vector_pop_back(vec_int_123);
            assert_null(ptr, "Pop back should 'pop' NULL, if the vector doesn't hold any elements.");
            vector_resize(vec_int_123, 6);
            assert_equals(6UL, vector_size(vec_int_123), "Vector size must be changed.");
            // Should elements be unaltered...?
        }
        test("Using a foreach",
            .set_up = vint_set_up,
            .tear_down = vint_tear_down
        )
        {
            for( int i = 1; i < 10; i++ )
            {
                vector_push_back_lit(vec_int, i);
            }
            // By default there's a variable call 'iter', that has value and pos
            // But if you pass a second parameter, that would be the name of the variable
            vector_foreach(vec_int) 
            {
                //   pos: 0 -> 9
                // value: 1 -> 10
                assert_equals((int)iter.pos, *iter.value - 1, NULL);
            }
            vector_visit(vec_int, vintprint);
            printf("\n");
        }
        test("Initializing a vector")
        {
            int* int_ptr = (int[]){9, 8, 7, 6};
            Vector(int) vec_from_ptr = vector_alloc(vec_from_ptr, .init_size = 4, .init_data = int_ptr);
            Vector(int) vector = vector_alloc(vector, VECTOR_INIT(1, 2, 3, 4, 5));
            vector_visit(vector, vintprint);
            vector_visit(vec_from_ptr, vintprint);
            printf("\n");
            vector_free(vector);
            vector_free(vec_from_ptr);
        }
        test("Inmutability",
            .set_up = vint_set_up,
            .tear_down = vint_tear_down
        )
        {
            // Depends on how the calling is made, you get a pointer to
            // another zone where the value is copied.
            int* value = vector_at(vec_int_123, 0);
            assert_equals(1, *value, "First value is 0.");
            (*value)++;
            assert_equals(1, *vector_at(vec_int_123, 0), "Value shouldn't be altered.");
            // But if the calling is as follow. You get a pointer inside the vector.
            value = vector_at(vec_int_123, 0, NULL);
            (*value)++;
            assert_equals(2, *vector_at(vec_int_123, 0), "Value should be altered.");
        }
    }

    suite("Using containers/vector.h with structues and unions")
    {
        test("Using using type Quaternion (union with anonimous struct)",
            .set_up = vquater_set_up,
            .tear_down = vquater_tear_down
        )
        {
            Vector(Quaternion) vec_quad = vector_alloc(vec_quad);
            // Because Quaternion is an union, we need double {} to put values on it,
            // unless you use named members to initialize the values
            vector_push_back_lit(vec_quad, {{ 1, 2, 3, 4 }});
            vector_push_back_lit_alt(vec_quad, { .i = 90 });
            vector_push_back_lit(vec_quad, {{ .a = 10, 9, 11, 12 }});
            vector_push_back_lit_alt(vec_quad, { .values = { 5, 6, 7, 8 }});
            Quaternion q, qa, qb;
            qa = *vector_at(vec_quad, 1);
            qb = *vector_at(vec_quad, 2);
            q = (Quaternion){{ qa.a + qb.a, qa.i + qb.i, qa.j + qb.j, qa.k + qb.k }};
            assert_equals(LSTRUCT(Quaternion, { 10, 99, 11, 12 }), q, NULL);
            vector_free(vec_quad);
        }
        test("Using using type Point (simple struct)")
        {
            Vector(Point) polygon = vector_alloc(polygon);
            vector_push_back_lit(polygon, { 1, 2, 3 });
            vector_push_back_lit_alt(polygon, { .y = 90 });
            vector_free(polygon);
        }
        test("Using using type VectorInt (meta vector)")
        {
            Vector(VectorInt) mat_int = vector_alloc(mat_int);
            vector_push_back_lit(mat_int, {vector_alloc_t(int)});
            vector_push_back_lit(mat_int, vector_alloc((VectorInt){}));
            vector_push_back_lit_alt(mat_int, { vector_alloc((VectorInt){}).vec } );
            vector_visit(mat_int, (Consumer_t(VectorInt*))vector_inner_free);
            vector_free(mat_int);
        }
        test("Using using type Vector(int) (meta vector literal)")
        {
            Vector(Vector(int)) mat_int_lit = vector_alloc(mat_int_lit, .elmdel = vector_inner_free);
            // Other ways to initialize
            //mat_int_lit = vector_alloc(mat_int_lit, .elmdel = vector_inner_free);
            //mat_int_lit = CAST_FROM(mat_int_lit)vector_alloc_t(Vector(int), .elmdel = vector_inner_free);
            // This cannot be done, it requires C23 and compiler support.
            //vector_push_back_lit(mat_int_lit, vector_alloc((Vector(int)){}));
            //vector_push_back_lit(mat_int_lit, vector_alloc((VectorInt){}));
            vector_push_back_lit(mat_int_lit, {vector_alloc_t(int)});
            vector_push_back_lit_alt(mat_int_lit, { vector_alloc_t(int) } );
            vector_push_back_lit_alt(mat_int_lit, { vector_alloc((VectorInt){}).vec } );
            vector_push_back_lit_alt(mat_int_lit, { vector_alloc((Vector(int)){}).vec } );
            Vector(int)* val0 = vector_at(mat_int_lit, 0);
            data_t(mat_int_lit)* val1 = vector_at(mat_int_lit, 1);
            Vector(int)* val2 = vector_at(mat_int_lit, 2);
            Vector(int)* val3 = vector_at(mat_int_lit, 3);
            for( int i = 0; i < 4; i++ )
            {
                vector_push_back_lit(*val0, i);
            }
            for( int i = 5; 0 < i; i-- )
            {
                vector_push_back_lit(*val1, i);
            }
            for_range(int, i, 0, 2, 8)
            {
                vector_push_back_lit(*val2, i);
            }
            for_range(int, i, 2, 2, 10)
            {
                vector_push_back_lit(*val3, i);
            }
            vector_foreach(mat_int_lit, i)
            {
                vector_foreach(*i.value, j)
                {
                    printf("%d ", *j.value);
                }
                printf("\n");
            }
            vector_free(mat_int_lit);
        }
    }
}

void vector_inner_free(void* vec)
{
    Vector** vec_ptr = vec;
    _vector_free(*vec_ptr);
}

int vcmp_int (int* a, int* b)
{
    return *a - *b;
}

void vint_set_up (void)
{
    vec_int = vector_alloc(vec_int);
    vec_int_123 = vector_alloc(vec_int_123);
    vector_push_back_lit(vec_int_123, 1);
    vector_push_back_lit(vec_int_123, 2);
    vector_push_back_lit(vec_int_123, 3);
}

void vint_tear_down (void)
{
    vector_free(vec_int);
    vector_free(vec_int_123);
}

void vintprint ( int* value )
{
    printf("%d, ", *value);
}

int vcmp_quaternion_assert(Quaternion a, Quaternion b)
{
    return a.a == b.a
        && a.i == b.i
        && a.j == b.j
        && a.k == b.k;
}

void vquater_set_up (void)
{
    vquater_3 = vector_alloc(vquater_3);
    vector_push_back_lit(vquater_3, LSTRUCT(Quaternion, {0, 1, 2, 3}));
    vector_push_back_lit(vquater_3, LSTRUCT(Quaternion, {0.1, 1.1, 2.1, 3.1}));
    vector_push_back_lit(vquater_3, LSTRUCT(Quaternion, {0.9, 1.9, 2.9, 3.9}));
}

void vquater_tear_down (void)
{
    vector_free(vquater_3);
}

char* vquater_str (Quaternion quatern)
{
    char* result = malloc(256);
    snprintf(result, 256, "Q(%.2f,%.2f,%.2f,%.2f)", quatern.a, quatern.i, quatern.j, quatern.k);
    return result;
}

#undef vector_print
void vector_print ( VectorInt vec )
{
    printf("[");
    int* init = vector_data(vec);
    bool comma = false;
    for( int* i = init; (size_t)(i - init) != vector_size(vec); i++ )
    {
        if (!comma)
        {
            printf("%d", *i);
            comma = true;
        }
        else
        {
            printf(", %d", *i);
        }
    }
    printf("]\n");
}
