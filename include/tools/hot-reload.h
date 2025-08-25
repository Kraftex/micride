#ifndef __HOT_RELOAD_H__
#define __HOT_RELOAD_H__
#ifdef HOT_RELOAD
#ifndef HR_TIMEOUT
#define HR_TIMEOUT 1
#endif

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <time.h>
#define XSTR(s) STR(s)
#define STR(s) #s

//Windows
#ifdef _WIN32
#include <libloaderapi.h>   //LoadLibraryW, GetProcAddress, FreeLibrary
#include <errhandlingapi.h> //GetLastError
typedef HMODULE dlib_t;
#define alloc_dlib(file) LoadLibraryW(file)
#define dlib_get(dlib, symbol) GetProcAddress(dlib, symbol)
//TODO: Make a function that works similar to dlerror
#define dlib_error()
#define free_dlib(dlib) FreeLibrary(dlib)
#else
//Unix (Linux)
#include <dlfcn.h> //dlopen, dlsym, dlclose, dlerror
typedef void* dlib_t;
#define alloc_dlib(file) dlopen(file, RTLD_NOW)
#define dlib_get(dlib, symbol) dlsym(dlib, symbol)
#define dlib_error() dlerror()
#define free_dlib(dlib) dlclose(dlib)
#endif/*_WIN32*/
typedef struct
{
    dlib_t lib;
    const char* h_file;
    const char* src_file;
    const char* dl_file;
    uint64_t hash;
    //Time when we fail to hash the file
    time_t fail;
} dlib_obj;
//https://www.codequoi.com/en/local-global-static-variables-in-c/#global-static-variables
static uint32_t n_dlib_objs = 0;
static dlib_obj** dlib_objs = NULL;

void hr_alloc_dlib_objs ( )
{
    if (dlib_objs)
        return;
    dlib_objs = (dlib_obj**)malloc(sizeof(dlib_obj*));
}

dlib_obj* hr_add_dlib_obj ( )
{
    hr_alloc_dlib_objs();
    dlib_obj* result = (dlib_obj*)malloc(sizeof(dlib_obj));
    dlib_objs[n_dlib_objs] = result;
    n_dlib_objs++;
    dlib_objs = (dlib_obj**)realloc(dlib_objs, sizeof(dlib_obj*) * n_dlib_objs);
    //dlib_objs[n_dlib_objs] = NULL;
    return result;
}

int hr_is_file_loaded ( const char* filename )
{
    for( uint32_t i = 0; i < n_dlib_objs; i++ )
    {
        //if (strcmp(filename, dlib_objs[n_dlib_objs]->h_file) == 0)
        if (filename == dlib_objs[i]->h_file) //Using only __FILE__, this is correct
            return 1;
    }
    return 0;
}

dlib_obj* hr_find_dlib_obj ( const char* filename )
{
    for( uint32_t i = 0; i < n_dlib_objs; i++ )
    {
        //if (strcmp(filename, dlib_objs[n_dlib_objs]->h_file) == 0)
        if (filename == dlib_objs[i]->h_file) //Using only __FILE__, this is correct
            return dlib_objs[i];
    }
    return NULL;
}

uint64_t fhash ( FILE* file )
{
    uint64_t result = 5381;
    int c;
    while ((c = fgetc(file)) != EOF)
        result = ((result << 5) + result) + c;
    return result;
}

uint64_t fnhash ( const char* filename )
{
    FILE* file = fopen(filename, "r");
    //Use time to check that the file doesn't exist and not is a problem
    //with the block when writting the file by another program
    if (!file)
    {
        fprintf(stderr, "%s: Couldn't find file '%s'\n", __func__, filename);
        exit(202);
    }
    uint64_t result = fhash(file);
    fclose(file);
    return result;
}

uint64_t hr_dlib_hash ( dlib_obj* dlibo )
{
    FILE* file = fopen(dlibo->src_file, "r");
    //Use time to check that the file doesn't exist and not is a problem
    //with the block when writting the file by another program
    if (!file)
    {
        if (difftime(time(NULL), dlibo->fail) < HR_TIMEOUT)
        {
            //Return last hash, while other program has made some changes on the file
            return dlibo->hash;
        }
        fprintf(stderr, "%s: Couldn't find file '%s'\n", __func__, dlibo->src_file);
        exit(202);
    }
    dlibo->fail = time(NULL);
    uint64_t result = fhash(file);
    fclose(file);
    return result;
}

//filename should have the following pattern: include/path/to/header.h
//then transform it into OBJDIR/path/to/header.DYLEX
char* hr_dlib_filename ( const char* filename )
{
    char* result = malloc(FILENAME_MAX);
    size_t dir_len = strlen(XSTR(OBJDIR)) + 2;
    strncpy(result, XSTR(OBJDIR) "/", dir_len);
    size_t file_len = strrchr(filename, '.') - filename - (strchr(filename, '/') - filename);
    strncpy(strchr(result, '/') + 1, strchr(filename, '/') + 1, file_len);
    strncpy(result + dir_len + file_len - 1, XSTR(DYLEX), strlen(XSTR(DYLEX)) + 1);
    printf(__FILE__ ":%s::%s\n", __func__, result);
    return result;
}

//filename should have the following pattern: include/path/to/header.h
//then transform it into SRCDIR/path/to/header.c
char* hr_src_filename ( const char* filename )
{
    char* result = malloc(FILENAME_MAX);
    size_t dir_len = strlen(XSTR(SRCDIR)) + 2;
    strncpy(result, XSTR(SRCDIR) "/", dir_len);
    size_t file_len = strrchr(filename, '.') - filename - (strchr(filename, '/') - filename);
    strncpy(strchr(result, '/') + 1, strchr(filename, '/') + 1, file_len);
    strncpy(result + dir_len + file_len - 1, "c", 2);
    printf(__FILE__ ":%s::%s\n", __func__, result);
    return result;
}

dlib_obj* hr_load_file ( const char* filename )
{
    printf("<< %s >>\n", __func__);
    dlib_obj* result = hr_add_dlib_obj();
    result->h_file = filename;
    result->dl_file = hr_dlib_filename(filename);
    result->src_file = hr_src_filename(filename);
    //Watch the source file changes
    result->hash = hr_dlib_hash(result);
    //result->hash = fnhash(result->src_file);
    result->lib = alloc_dlib(result->dl_file);
    if (!result->lib)
    {
        fprintf(stderr, "%s: When loading library '%s'\n", __func__, result->dl_file);
        fprintf(stderr, "%s: %s\n", __func__, dlib_error());
        exit(200);
    }
    return result;
}

int hr_has_dlib_file_changed ( dlib_obj* dlibo )
{
    //return fnhash(dlibo->src_file) != dlibo->hash;
    return hr_dlib_hash(dlibo) != dlibo->hash;
}

void* hr_dlib_get ( dlib_obj* dlibo, const char* symbol )
{
    printf("<< %s:%s >>\n", __func__, symbol);
    void* result = dlib_get(dlibo->lib, symbol);
    if (!result)
    {
        fprintf(stderr, "%s: When loading symbol '%s'\n", __func__, symbol);
        fprintf(stderr, "%s: %s\n", __func__, dlib_error());
        exit(201);
    }
    return result;
}

void hr_reload_dlib ( dlib_obj* dlibo )
{
    printf("<< %s >>\n", __func__);
    char* command = malloc(FILENAME_MAX);
    sprintf(command, "make %s", dlibo->dl_file);
    free_dlib(dlibo->lib);
    system(command);
    dlibo->lib = alloc_dlib(dlibo->dl_file);
    free(command);
}
//Create hot-reload name for a variable
#define HR(var) __hr_##var
//Initialize some variables for hot-reloading on the actual function
#define HR_INIT()               \
static uint64_t local_hash = 0; \
static int local_changed = 0;   \
static dlib_obj* local_dlib
//End for hot-reloading
#define HR_END()                                    \
do {                                                \
    if (local_changed)                              \
        local_changed = 0;                          \
    if (local_hash != local_dlib->hash)             \
    {                                               \
        local_dlib->hash = hr_dlib_hash(local_dlib);\
        local_hash = local_dlib->hash;              \
    }                                               \
}                                                   \
while(0)


//TODO: Move update hash to a macro called HR_END
//The most generic way
//what: Symbol to load
//where: Where to load, a pointer variable to store the symbol loaded
#define HR_FOR(what, where)                         \
do {                                                \
    if (!hr_is_file_loaded(__FILE__))               \
    {                                               \
        dlib_obj* dlibo = hr_load_file(__FILE__);   \
        where = hr_dlib_get(dlibo, #what);          \
        local_hash = dlibo->hash;                   \
        local_dlib = dlibo;                         \
        local_changed = 1;                          \
    }                                               \
    else if (local_changed)                         \
    {                                               \
        where = hr_dlib_get(local_dlib, #what);     \
    }                                               \
    else if (local_hash != local_dlib->hash)        \
    {                                               \
        where = hr_dlib_get(local_dlib, #what);     \
    }                                               \
    else if (hr_has_dlib_file_changed(local_dlib))  \
    {                                               \
        hr_reload_dlib(local_dlib);                 \
        where = hr_dlib_get(local_dlib, #what);     \
    }                                               \
    else if (!where)                                \
    {                                               \
        where = hr_dlib_get(local_dlib, #what);     \
    }                                               \
} while(0)
//Generic way
//what: Symbol to load
#define HR_LOAD(what)                               \
do {                                                \
    if (!hr_is_file_loaded(__FILE__))               \
    {                                               \
        dlib_obj* dlibo = hr_load_file(__FILE__);   \
        hr_dlib_get(dlibo, #what);                  \
        local_hash = dlibo->hash;                   \
        local_dlib = dlibo;                         \
        local_changed = 1;                          \
    }                                               \
    else if (local_changed)                         \
    {                                               \
        hr_dlib_get(local_dlib, #what);             \
    }                                               \
    else if (local_hash != local_dlib->hash)        \
    {                                               \
        hr_dlib_get(local_dlib, #what);             \
    }                                               \
    else if (hr_has_dlib_file_changed(local_dlib))  \
    {                                               \
        hr_reload_dlib(local_dlib);                 \
        hr_dlib_get(local_dlib, #what);             \
    }                                               \
} while(0)

//Check if the file is loaded
// Load if not found
// Reload if has changed
//Extract function as (void (*)())
#define HR_FOR_FUNC(func)           \
static void (*__hr_##func)() = NULL;\
HR_FOR(func, __hr_##func);          \
__hr_##func
//Extract function as (ret_t (*)())
//return value is on variable 'result'
#define HR_RESULT_FOR(ret_t, func)  \
ret_t result;                       \
ret_t (*real_func)();               \
do {                                \
                                    \
} while(0);                         \
result = real_func
//Use with variables without static modifier
#define HR_FOR_VAR(type, var)   \
static type* __hr_##var;        \
HR_FOR(var, __hr_##var)
#else //NOT HOT RELOAD

#endif/*HOT_RELOAD*/

#endif/*__HOT_RELOAD_H__*/

/*
Cada llamada a una funcion, provoque que se revise si es necesario compilar
Compilaría y cargaría el modulo
 * */
