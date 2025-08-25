#ifndef __MACRO_TRICKS_H__
#define __MACRO_TRICKS_H__

#define CONCAT(x, y) _CONCAT(x,y)
#define _CONCAT(x, y) x##y

#define STR(x) _STR(x)
#define _STR(x) #x

#define NNARGS 10, 9, 8, 7, 6, 5, 4, 3, 2, 1//, 0
#define __NARGS(_1, _2, _3, _4, _5, _6, _7, _8, _9, _10, N, ...) N
#define _NARGS(...) __NARGS(__VA_ARGS__)
#define NARGS(...) _NARGS(__VA_ARGS__, NNARGS)
#define NFUNC(name, ...) CONCAT(name, NARGS(__VA_ARGS__)) (__VA_ARGS__)

#define LARRAY(type, ...) ((type[]){__VA_ARGS__})
#define LSTRUCT(type, ...) ((type){__VA_ARGS__})

#define CAST(type) (type)
#define CAST_FROM(expr) CAST(__typeof__(expr))
#define REINTERPRET_CAST(type) *(type*)(void*)&
#define REINTERPRET_CAST_FROM(expr) REINTERPRET_CAST(__typeof__(expr))

#endif/*__MACRO_TRICKS_H__*/
