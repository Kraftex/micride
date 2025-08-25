/*
 * This header put some common types of function pointers to use on declarations of functions.
 * */

#ifndef __FUCNTIONS_H__
#define __FUCNTIONS_H__

#include <stdbool.h>

typedef void  (*Callback)   ( );
typedef void  (*Procedure)  (void);
typedef void  (*Consumer)   (void*);
typedef void  (*BiConsumer) (void*, void*);
typedef void* (*Supplier)   (void);
typedef void* (*Function)   (void*);
typedef bool  (*Predicate)  (void*);

//Common interface functions for struct pointers
typedef void* (*Constructor) ( );
typedef void  (*Destructor)  (void*);
typedef int   (*Comparator)  (void*, void*);
//                            dst  , src    (Similar to memcpy)
typedef void  (*Copy)        (void*, void*);

// Macros for typing more easy
#define Consumer_t(type)        void  (*) (type)
#define BiConsumer_t(type)      void  (*) (type, type)
#define Supplier_t(type)        type  (*) (void)
#define Function_t(ret_t, type) ret_t (*) (type)
#define Predicate_t(type)       bool  (*) (type)
#define Constructor_t(type)     type  (*) ()
#define Destructor_t(type)      void  (*) (type)
#define Comparator_t(type)      int   (*) (type, type)
#define Copy_t(type)            void  (*) (type, type)

#endif/*__FUCNTIONS_H__*/
