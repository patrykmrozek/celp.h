    /*
 * celp.h - single header generic C util library.
 *
 * Provides many useful features like:
 *  celp_log - comprehensive and detailed logger
 *  celp_da - generic dynamic array implementation
 *  celp_ll - generic doubly linked list implementation
 *  celp_links - intrusive linked list implementation
 *  celp_map - generic hashmap implementation
 *  celp_str/strv - string/string-view implementation
 *  celp_arena - arena allocator
 *  CELP_TEST - a lightweight unit testing framework
 *  CELP_PROFILE - a lightweight profiling framework
 *  CELP_MATH - generic linear algebra
 *  celp_time - simple time utility
 *
 * Additional Features:
 *
 *  CELP_STRIP_PREFIX - if defined before you include celp, it strips every
 *  macro, function, type of the word "celp". An extra thing you can do with
 *  this is, say you strip celp_log() of it's prefix, which leaves you with
 *  "log()", this wil surely clash with an existing log function, and so you 
 *  have the ability of "undefining" the stripped version for specific names
 *  like this.
 *  
 *  optional error handling - all generic data type macros have the option to 
 *  either take in a celp_err_t as the last arg or not. This is possible by 
 *  implementing all of the internal macros with  errors assumed to be present,
 *  and declaring the public version with a variadic optional final parameter
 *  in the place of the error. If errors are enabled, the argument will be read 
 *  as the error and error handling will proceed as normal, but if nothing is 
 *  passed in here, this final argument is internally set to NULL, and within
 *  the _init macro helper, if the error is null, a local error is used, which 
 *  allows for error handling to persist internally, and only report to 
 *  _celp_last_err instead.
 */

#ifndef _CELP_H
#define _CELP_H

#ifndef CELP_DEF
#define CELP_DEF
#endif //CELP_DEF

#ifndef CELP_DEF_SI
#define CELP_DEF_SI static inline
#endif //CELP_DEF_SI

#ifndef CELP_ASSERT
#include <assert.h>
#define CELP_ASSERT assert
#endif //CELP_ASSERT

#ifndef CELP_FREE
#include <stdlib.h>
#define CELP_FREE free
#endif //CELP_FREE

#ifndef CELP_REALLOC
#include <stdlib.h>
#define CELP_REALLOC realloc
#endif //CELP_REALLOC

#ifndef CELP_MALLOC
#include <stdlib.h>
#define CELP_MALLOC malloc
#endif //CELP_MALLOC

#ifndef CELP_CALLOC
#include <stdlib.h>
#define CELP_CALLOC calloc
#endif //CELP_CALLOC

#include <stdio.h>
#include <stdlib.h>
#include <stddef.h>
#include <stdarg.h>
#include <string.h>
#include <stdint.h>
#include <time.h>

#define CELP_TRUE  1
#define CELP_FALSE 0

#define celp_f32   float
#define celp_f64   double
#define celp_u8    uint8_t
#define celp_u16   uint16_t
#define celp_u32   uint32_t
#define celp_u64   uint64_t
#define celp_i8    int8_t
#define celp_i16   int16_t
#define celp_i32   int32_t
#define celp_i64   int64_t
#define celp_usize size_t
#define celp_isize ssize_t
#define celp_bool  celp_u8
#define celp_b32   celp_u32
typedef char* celp_charp;
typedef const char* celp_ccharp;

#define CELP_EXTENSION __extension__

#define CELP_STMT_START do {
#define CELP_STMT_END   } while(0)

#define CELP_EXPR_START CELP_EXTENSION ({
#define CELP_EXPR_END   })

/* Misc */
#define CELP_COMP(a, b) \
    memcmp(&(a), &(b), sizeof(a))

#define CELP_SWAP(a, b) \
    CELP_STMT_START \
        typeof((a)) _tmp = (a); \
        (a) = (b); \
        (b) = _tmp; \
    CELP_STMT_END

#define CELP_MAX(a, b) (((a) > (b)) ? (a) : (b))
#define CELP_MIN(a, b) (((a) < (b)) ? (a) : (b))

#define CELP_CLAMP_MIN(x, min) ((x) < (min) ? (min) : (x))
#define CELP_CLAMP_MAX(x, max) ((x) > (max) ? (max) : (x))
#define CELP_CLAMP(x, min, max) \
    ((x) < (min) ? (min) : (x) > (max) ? (max) : (x))

#define _CELP_CAT(a, b) a##b
#define CELP_CAT(a, b) _CELP_CAT(a, b)

#define _CELP_CATTT(a, b, c) a##b##c
#define CELP_CATTT(a, b, c) _CELP_CATTT(a, b, c)

#define CELP_STRUCT(prefix) CELP_CAT(prefix, _s)
#define CELP_TYPE(prefix)   CELP_CAT(prefix, _t)
#define CELP_ENUM(prefix)   CELP_CAT(prefix, _e)

//djb2 hash alg
#define CELP_HASH(buffer, buffer_size) \
    CELP_EXPR_START \
        uint32_t _hash = 5381; \
        for (size_t _i = 0; _i < buffer_size; _i++) { \
            _hash = ((_hash << 5) + _hash) + (uint32_t)buffer[_i]; \
        } \
        _hash; \
    CELP_EXPR_END

// celp time
#define celp_time_t celp_u64

#define CELP_TIME_TO_S(t)   ((celp_f64)(t) / 1000000000.0) 
#define CELP_TIME_TO_MS(t)  ((celp_f64)(t) / 1000000.0) 
#define CELP_TIME_TO_US(t)  ((celp_f64)(t) / 1000.0) 

CELP_DEF_SI celp_time_t
celp_time_now(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);

    //returns nanosec
    return (celp_time_t)ts.tv_sec * 1000000000ULL + 
           (celp_time_t)ts.tv_nsec;
}

/* celp errors */
/*
 * almost every macro defined later on has a possibility of failure, so we need
 * a way to track and catch errors. I made the explicit error functionality 
 * optional. Errors are optional, for every macro that can fail, you can pass 
 * in an extra argument "err", which is a *celp_err_t, then this err is updated
 * if any errors are encountered through calling said macro. Otherwise, if you
 * don't pass this arg in, the error handling persists under the hood, and still
 * reports to celp_err_last.
 *
 * Aside from explicit error handling within each macro, there is also 
 * _celp_last_err, which records the last error that occured, along with where.
 * This can be accessed by the helper functions celp_last_err*() to get the err
 * or print etc..
 */
typedef enum celp_err_s {
    CELP_ERR_OK = 0,
    CELP_ERR_TYPE,
    CELP_ERR_OOB,
    CELP_ERR_ALLOC,
    CELP_ERR_EMPTY,
    CELP_ERR_ARG,
    CELP_ERR_MISSING,
    CELP_ERR_INVALID,
    CELP_ERR_UNKNOWN,

    CELP_ERR_FOPEN,
    CELP_ERR_FSEEK,
    CELP_ERR_FTELL,
    CELP_ERR_FREAD,
} celp_err_t;

CELP_DEF_SI celp_ccharp 
celp_err_to_str(celp_err_t err)
{
    switch(err) {
        case CELP_ERR_OK:      return "CELP_ERR_OK"; 
        case CELP_ERR_TYPE:    return "CELP_ERR_TYPE"; 
        case CELP_ERR_OOB:     return "CELP_ERR_OOB"; 
        case CELP_ERR_ALLOC:   return "CELP_ERR_ALLOC"; 
        case CELP_ERR_EMPTY:   return "CELP_ERR_EMPTY"; 
        case CELP_ERR_ARG:     return "CELP_ERR_ARG"; 
        case CELP_ERR_MISSING: return "CELP_ERR_MISSING"; 
        case CELP_ERR_INVALID: return "CELP_ERR_INVALID"; 
        case CELP_ERR_FOPEN:   return "CELP_ERR_FOPEN"; 
        case CELP_ERR_FSEEK:   return "CELP_ERR_FSEEK"; 
        case CELP_ERR_FTELL:   return "CELP_ERR_FTELL"; 
        case CELP_ERR_FREAD:   return "CELP_ERR_FREAD"; 
        default:               return "CELP_ERR_UNKNOWN";
    }
}

typedef struct celp_err_info_s {
    celp_err_t err_code;
    celp_ccharp file;
    celp_ccharp func;
    celp_usize line;
} celp_err_info_t;

static celp_err_info_t _celp_last_err = {
    .err_code = CELP_ERR_OK,
    .file = "",
    .func = "",
    .line = 0,
};

CELP_DEF_SI void 
celp_last_err_clear(void)
{
    _celp_last_err.err_code = CELP_ERR_OK;
    _celp_last_err.file = "";
    _celp_last_err.func = "";
    _celp_last_err.line = 0;
}

CELP_DEF_SI celp_err_info_t 
celp_last_err_info(void)
{
    return _celp_last_err;
}

CELP_DEF_SI celp_err_t 
celp_last_err(void)
{
    return _celp_last_err.err_code;
}

CELP_DEF_SI void
celp_last_err_print(void)
{
    printf("%s - %s:%s:%zu\n",
            celp_err_to_str(_celp_last_err.err_code),
            _celp_last_err.file,
            _celp_last_err.func,
            _celp_last_err.line);
}

#define _celp_err_arg(...) \
    _celp_err_arg_impl(__VA_OPT__(__VA_ARGS__,) NULL)

#define _celp_err_arg_impl(err, ...) (err)

#define _celp_err_clear(err) \
    (*(err) = CELP_ERR_OK)

#define _celp_err_set(err, err_code) \
    (*(err) = (err_code))

#define _celp_err_failed(err) \
    (*(err) != CELP_ERR_OK)

#define _celp_err_set_last(_code, _file, _func, _line) \
    CELP_STMT_START \
        _celp_last_err.err_code = (_code); \
        _celp_last_err.file = (_file); \
        _celp_last_err.func = (_func); \
        _celp_last_err.line = (_line); \
    CELP_STMT_END

#define _celp_err_raise(err, err_code, fname) \
    CELP_STMT_START \
        _celp_err_set((err), (err_code)); \
        _celp_err_set_last((err_code), __FILE__, #fname, __LINE__); \
    CELP_STMT_END

/* celp macro definintion helpers */
/*
 * These helpers are to aid the implementation and design of the macros.
 * Some helpers are split into two categories, statement and expression, to 
 * deal with their corresponding macro types.
 *
 * _init helpers deal with defining and initializing necessary labels, errors,
 * etc..
 *
 * *_clean helpers deal with macros that require cleanup after an error occurs
 * (for example any init macro that allocs, but later some error occurs)
 *
 * Expressions initialize a return value under the hood "_celp_return", and
 * "returns" said value when _celp_expr_return is called. This is done to
 * enforce declaring this return value before any error handling is done.
 *
 * _celp_stmt_end exixts only so that all of our error handling helpers like 
 * _require or _propogate etc.. don't break, since they all refer to the out
 * label, though macros can't actually return anything obviously.
 */
#define _celp_clean_label(fname) celp_clean_##fname
#define _celp_out_label(fname) celp_out_##fname

#define _celp_err_init(err) \
    celp_err_t *_celp_err_in = (err); \
    celp_err_t _celp_err_local = CELP_ERR_OK; \
    celp_err_t *_celp_err = (_celp_err_in) ? _celp_err_in : \
                                             &_celp_err_local; \
    _celp_err_clear(_celp_err); \

#define _celp_init(err, fname) \
     __label__ _celp_out_label(fname); \
     _celp_err_init((err)); \

#define _celp_init_clean(err, fname) \
     __label__ _celp_clean_label(fname); \
     __label__ _celp_out_label(fname); \
     _celp_err_init((err)); \

#define _celp_expr_init(return_t, err, fname) \
    _celp_init((err), fname); \
    return_t _celp_return = {0};

#define _celp_stmt_init(err, fname) \
   _celp_init((err), fname); 

#define _celp_expr_init_clean(return_t, err, fname) \
    _celp_init_clean((err), fname); \
    return_t _celp_return = {0};

#define _celp_stmt_init_clean(err, fname) \
   _celp_init_clean((err), fname); 

#define _celp_goto_clean(fname) \
    goto _celp_clean_label(fname);

#define _celp_goto_out(fname) \
    goto _celp_out_label(fname);

#define _celp_fail(err_code, fname) \
    CELP_STMT_START \
        _celp_err_raise(_celp_err, (err_code), fname); \
        _celp_goto_out(fname); \
    CELP_STMT_END

#define _celp_require(cond, err_code, fname) \
    CELP_STMT_START \
        if (!(cond)) { \
            _celp_fail((err_code), fname); \
        } \
    CELP_STMT_END

#define _celp_fail_clean(err_code, fname) \
    CELP_STMT_START \
        _celp_err_raise(_celp_err, (err_code), fname); \
        _celp_goto_clean(fname); \
    CELP_STMT_END

#define _celp_require_clean(cond, err_code, fname) \
    CELP_STMT_START \
        if (!(cond)) { \
            _celp_fail_clean((err_code), fname); \
        } \
    CELP_STMT_END

#define _celp_propogate(fname) \
    CELP_STMT_START \
        if (_celp_err_failed(_celp_err)) { \
            _celp_goto_out(fname); \
        } \
    CELP_STMT_END

#define _celp_propogate_clean(fname) \
    CELP_STMT_START \
        if (_celp_err_failed(_celp_err)) { \
            _celp_goto_clean(fname); \
        } \
    CELP_STMT_END

#define _celp_clean(fname) \
    _celp_goto_out(fname); \
    _celp_clean_label(fname):

#define _celp_expr_return(fname) \
    _celp_out_label(fname): \
        _celp_return;

/* func return */
#define _celp_expr_returnf(fname) \
    _celp_out_label(fname): \
        return _celp_return;


#define _celp_stmt_end(fname) \
    _celp_out_label(fname): \
        ((void)0) \

/* celp logging */
/*
 * celp_log() is designed to be a detailed logger, giving the user absolute 
 * control. Logging can be enabled by adding one or more of the 
 * following compiler flags:
 *     - LOG_MODE_INFO
 *     - LOG_MODE_DEBUG
 *     - LOG_MODE_TRACE
 *     - LOG_MODE_ERROR
 *     - LOG_MODE_ALL
 *
 *celp_log(celp_u8 level,         - log level, the lower the level, the higher
                                    the priority
           celp_log_t log,        - log type
           celp_ccharp file,      - __FILE__
           celp_ccharp function,  - __FUNCTION__
           celp_u32 line,         - __LINE__
           FILE *out,             - which output to write to (e.g stdout,..)
           celp_charp buff,            - which buffer to write to
           celp_u32 bufflen,      - size of said buffer
           celp_ccharp tag,       - log tag (e.g "[ERROR] ") - gets prepended
           const char* fmt_string,- format string ("x: %f, y: %f")
           ...);                  - variadic arguments to fill the fmt_string
 *
 * That being said, There exist many user friendly macro 
 * wrappers for general use.
 *
 * celp_log_level_t is a private enumeration. It is defined this way so that
 * a user can call the wrapper enums defined below which automatically override
 * unecessary parameters based on the log type (except for CELP_LOG_NONE). For 
 * example, with INFO and DEBUG logs, we don't care to log any tracing 
 * information, so it is overridden with NULL'd out values. On the other hand,
 * ERROR and TRACE do need tracing information, so we automatically fill this 
 * out when this "enum" is passed in. These can be called as follows:
 *
 *     celp_log(0, CELP_LOG_INFO, "[MY TAG] ", "what is this: %f", x);
 *     celp_log(0, CELP_LOG_ERROR, "[FAIL] ", "what is that: %d", y);
 *
 * Then, theres our highest level of abstraction macros, which fill out every 
 * field for the user, bar the fmt string and args. These can be called as
 * follows:
 *  
 *     CELP_INFO("Something!");
 *     CELP_ERROR("X incorrect value! %f", x);
 *
 * And finally an example using the function wihtout any wrappers:
 *
 *     celp_charp name = "John";
 *     celp_u32 buffer_len = 256;
 *     char buffer[buffer_len];
 *     celp_log(0, CELP_LOG_NONE, __FILE__, __FUNCTION__, __LINE__,
 *              stdout, buffer, buffer_len, "[MY INFO] ", 
 *              "Hello my name is %s", name);
 */

typedef enum celp_log_e {
   CELP_LOG_NONE, /* if user wants explicit functionality */
   _CELP_LOG_INFO,
   _CELP_LOG_DEBUG,
   _CELP_LOG_ERROR,
   _CELP_LOG_TRACE,
} celp_log_t;

#define CELP_LOG_INFO  (celp_log_t)_CELP_LOG_INFO,  NULL, NULL, 0, \
                                   stdout, NULL, 0
#define CELP_LOG_DEBUG (celp_log_t)_CELP_LOG_DEBUG, NULL, NULL, 0, \
                                   stdout, NULL, 0
#define CELP_LOG_ERROR (celp_log_t)_CELP_LOG_ERROR, \
                                   __FILE__, __FUNCTION__, __LINE__, \
                                   stderr, NULL, 0
#define CELP_LOG_TRACE (celp_log_t)_CELP_LOG_TRACE, \
                                   __FILE__, __FUNCTION__, __LINE__, \
                                   stderr, NULL, 0

CELP_DEF void celp_log(celp_u8 level,
                       celp_log_t log,
                       celp_ccharp file,
                       celp_ccharp function,
                       celp_u32 line,
                       FILE *out,
                       celp_charp buff,
                       celp_u32 bufflen,
                       celp_ccharp tag,
                       const char* fmt_string,
                       ...);

#if defined(LOG_MODE_ALL) ||   \
    defined(LOG_MODE_INFO) ||  \
    defined(LOG_MODE_DEBUG) || \
    defined(LOG_MODE_ERROR) || \
    defined(LOG_MODE_TRACE) 
    
    #define CELP_LOG_MODE_ENABLED

#endif // LOG_MODE_ENABLED


#ifdef CELP_LOG_MODE_ENABLED

    #define CELP_INFO(fmt, ...)       celp_log(0,   CELP_LOG_INFO,  "[INFO] ", \
                                               fmt, ##__VA_ARGS__)
    #define CELP_DEBUG(lvl, fmt, ...) celp_log(lvl, CELP_LOG_DEBUG, "[DEBUG] ", \
                                               fmt, ##__VA_ARGS__)
    #define CELP_ERROR(fmt, ...)      celp_log(0,   CELP_LOG_ERROR, "[ERROR] ", \
                                               fmt, ##__VA_ARGS__)
    #define CELP_TRACE(lvl, fmt, ...) celp_log(lvl, CELP_LOG_TRACE, "[TRACE] ", \
                                               fmt, ##__VA_ARGS__)
    #define CELP_BREAK(lvl)           celp_log(lvl,   _CELP_LOG_DEBUG, NULL, \
                                               NULL, 0, stdout, NULL, 0, \
                                               "", "");
#else
                       
#define CELP_INFO(...)  ((void)0)
#define CELP_DEBUG(...) ((void)0)
#define CELP_ERROR(...) ((void)0)
#define CELP_TRACE(...) ((void)0)
#define CELP_BREAK(...) ((void)0)
                               

#endif //CELP_MODE_ENABLED

/* generic data types and macros */
/*
 * The following are definitions for various generic abstract data types. The 
 * convention for defining, instantiating and using these is as follows:
 *     celp_example(TYPE);
 *     celp_example_t(TYPE) object;
 *     celp_example_init(&object);
 *     celp_example_operation(&object);
 *     celp_example_free(&object);
 *
 *  Under the hood, when celp_example(TYPE) is called, it dynamically generates
 *  and defines the structure for the specific type passed in, and can from
 *  then on be referenced by the same macro with the _t suffix.
 */

/* celp dynamic array */
/*
 * Generic dynamic array implementation (celp_da). This one is relatively 
 * simple. The structure holds an array of items, a count describing how many 
 * items are in the array and the capacity of items. Upon initialization of the
 * da, we allocate initial capacity. Then when we append, we simply check if 
 * adding one more item would exceed the capcity. If not, we just insert our 
 * item into the next slot, but if it does exceed, we reallocate the items to 
 * a block with double the size.
 *
 * Example:
 *     celp_da(int);
 *     celp_da_t(int) dynamic;
 *     celp_da_init(&dyamic);
 *     celp_da_append(&dynamic, 1);
 *     celp_da_append(&dynamic, 2);
 *     celp_da_append(&dynamic, 3);
 *     celp_da_append(&dynamic, 4);
 *
 *     celp_err_t err;
 *     int popped = celp_da_pop(&dyamic);
 *
 *     celp_da_foreach(&dynamic, item) {
 *         *item++;
 *     }
 *
 * TODO: realloc when shrinking.
 */
#define _da(T) celp_da_##T
#define celp_da_s(T) CELP_STRUCT(_da(T))
#define celp_da_t(T) CELP_TYPE(_da(T))

#define celp_da(T) \
    typedef struct celp_da_s(T) { \
        T* items; \
        celp_usize count; \
        celp_usize capacity; \
    } celp_da_t(T);

#define CELP_DA_INITIAL_CAPACITY 256

#define _da_items_t(da) typeof((da)->items)
#define _da_item_t(da)  typeof(*(da)->items)

#define _celp_da_clear(da) \
    CELP_STMT_START \
        (da)->items = NULL;\
        (da)->count = 0;\
        (da)->capacity = 0;\
    CELP_STMT_END

#define _celp_da_reserve(da, expected_capacity, err) \
    CELP_STMT_START\
        _celp_stmt_init((err), da_reserve); \
        \
        if ((expected_capacity) > (da)->capacity) {\
            celp_usize _new_capacity = (da)->capacity; \
            \
            if (_new_capacity == 0) {\
                _new_capacity = CELP_DA_INITIAL_CAPACITY;\
            }\
            while (_new_capacity < expected_capacity) {\
                _new_capacity *= 2;\
            }\
            _da_items_t((da)) _new_items = \
                CELP_REALLOC((da)->items, _new_capacity * sizeof((da)->items[0]));\
            \
            _celp_require(_new_items != NULL, CELP_ERR_ALLOC, da_reserve); \
            \
            (da)->items = _new_items; \
            (da)->capacity = _new_capacity; \
        }\
        _celp_stmt_end(da_reserve); \
    CELP_STMT_END

#define _celp_da_resize(da, size, err) \
    CELP_STMT_START \
        _celp_stmt_init((err), da_resize); \
        \
        _celp_da_reserve((da), (size), _celp_err); \
        _celp_propogate(da_resize); \
        (da)->count = (size); \
        \
        _celp_stmt_end(da_resize); \
    CELP_STMT_END

#define _celp_da_append(da, item, err) \
    CELP_STMT_START\
        _celp_stmt_init((err), da_append); \
        \
        _celp_da_reserve((da), (da)->count + 1, _celp_err);\
        _celp_propogate(da_append); \
        \
        (da)->items[(da)->count++] = (item);\
        \
        _celp_stmt_end(da_append); \
    CELP_STMT_END

#define _celp_da_append_n(da, new_items, new_items_count, err) \
    CELP_STMT_START \
        _celp_stmt_init((err), da_append_many); \
        \
        _celp_da_reserve((da), (da)->count + (new_items_count), _celp_err); \
        _celp_propogate(da_append_many); \
        \
        memcpy((da)->items + (da)->count, (new_items), \
               (new_items_count)*sizeof(*(da)->items)); \
        (da)->count += (new_items_count); \
        \
        _celp_stmt_end(da_append_many); \
    CELP_STMT_END

#define _celp_da_last(da, err) \
    CELP_EXPR_START \
        _celp_expr_init(_da_item_t((da)), (err), da_last); \
        _celp_require((da)->count > 0, CELP_ERR_EMPTY, da_last); \
        \
        _celp_return = (da)->items[(da)->count-1]; \
        \
        _celp_expr_return(da_last); \
     CELP_EXPR_END

#define _celp_da_pop(da, err) \
    CELP_EXPR_START \
        _celp_expr_init(_da_item_t((da)), (err), da_pop); \
        _celp_require((da)->count > 0, CELP_ERR_EMPTY, da_pop); \
        \
        _celp_return = (da)->items[--(da)->count]; \
        \
        _celp_expr_return(da_pop); \
    CELP_EXPR_END

#define _celp_da_remove(da, idx, err) \
    CELP_EXPR_START \
        _celp_expr_init(_da_item_t((da)), (err), da_remove); \
        _celp_require((idx) < (da)->count, CELP_ERR_OOB, da_remove); \
        \
        _da_item_t((da)) _temp = (da)->items[(idx)]; \
        (da)->items[(idx)] = _celp_da_last((da), _celp_err); \
        _celp_propogate(da_remove); \
        \
        (da)->items[(da)->count-1] = _temp; \
        \
        _celp_return = _celp_da_pop((da), _celp_err); \
        _celp_propogate(da_remove); \
        \
        _celp_expr_return(da_remove); \
    CELP_EXPR_END

#define _celp_da_free(da, err) \
    CELP_STMT_START \
        _celp_stmt_init((err), da_free); \
        _celp_require((da) != NULL && (da)->items != NULL, \
                      CELP_ERR_ARG, da_free); \
        CELP_FREE((da)->items); \
        _celp_da_clear(da); \
        \
        _celp_stmt_end(da_free); \
    CELP_STMT_END

/* <<<<<<<< celp dynamic array public api >>>>>>>> */
#define celp_da_init(da)     _celp_da_clear((da))
#define celp_da_clear(da)    ((da)->count = 0)
#define celp_da_is_empty(da) ((da)->count == 0)

#define celp_da_reserve(da, expected_capacity, ...) \
    _celp_da_reserve((da), (expected_capacity), _celp_err_arg(__VA_ARGS__))

#define celp_da_resize(da, size, ...) \
    _celp_da_resize((da), (size), _celp_err_arg(__VA_ARGS__))

#define celp_da_append(da, item, ...) \
    _celp_da_append((da), (item), _celp_err_arg(__VA_ARGS__))

#define celp_da_append_n(da, new_items, new_items_count, ...) \
    _celp_da_append_n((da), (new_items), (new_items_count), \
                         _celp_err_arg(__VA_ARGS__))

#define celp_da_last(da, ...) \
    _celp_da_last((da), _celp_err_arg(__VA_ARGS__))

#define celp_da_pop(da, ...) \
    _celp_da_pop((da), _celp_err_arg(__VA_ARGS__))

#define celp_da_remove(da, idx, ...) \
    _celp_da_remove((da), (idx), _celp_err_arg(__VA_ARGS__))

#define celp_da_foreach(da, i) \
    for (_da_item_t((da))* (i) = (da)->items; \
         (i) < (da)->items + (da)->count; \
         (i)++)

#define celp_da_free(da, ...) \
    _celp_da_free((da), _celp_err_arg(__VA_ARGS__))

#define celp_da_info(da) \
    do{ \
        CELP_INFO("Dynamic Array at: %p, Capacity: %zu, Count: %zu\n", \
             (da), (da)->capacity, (da)->count); \
    CELP_STMT_END

/* celp linked list implementation */
/*
 * Generic linked list implementation (celp_ll). The ll is a bit more
 * interesting, as with every definition, we actually need to define two types,
 * Both the node and the list. The linked list is accessed by the celp_ll 
 * prefix, while the node is accessed by the celp_lln prefix.
 *
 * Example:
 *     celp_err_t err;
 *
 *     celp_ll(int);
 *     celp_ll_t(int) linked;
 *     celp_ll_init(&linked);
 *
 *     celp_ll_add(&linked, 5);
 *     celp_ll_add(&linked, 10);
 *
 *     int last = celp_ll_get_last(&linked);
 *
 *     celp_ll_foreach(&linked, _node) {
 *         _node->data++;
 *     }
 *
 *     celp_lln_t(int) node = celp_ll_get_at_index_node(&linked, 1);
 */
#define _lln(T) celp_lln_##T
#define celp_lln_s(T) CELP_STRUCT(_lln(T))
#define celp_lln_t(T) CELP_TYPE(_lln(T))

#define _ll(T) celp_ll_##T
#define celp_ll_s(T)  CELP_STRUCT(_ll(T))
#define celp_ll_t(T)  CELP_TYPE(_ll(T))

#define celp_ll(T) \
    typedef struct celp_lln_s(T) { \
        T data; \
        struct celp_lln_s(T)* prev; \
        struct celp_lln_s(T)* next; \
    } celp_lln_t(T); \
    \
    typedef struct celp_ll_s(T) { \
        celp_lln_t(T) *head; \
        celp_lln_t(T) *tail; \
        celp_usize count; \
    } celp_ll_t(T);

#define _lln_t(ll)      typeof((ll)->head)
#define _lln_data_t(ll) typeof((ll)->head->data)

#define _celp_ll_create_node(ll, x, p, n, err) \
    CELP_EXPR_START \
        _celp_err_clear((err)); \
        _lln_t((ll)) _node = CELP_MALLOC(sizeof(*((ll)->head))); \
        if (!_node) {\
            _celp_err_raise((err), CELP_ERR_ALLOC, ll_create_node); \
        } else { \
            _node->data = (x); \
            _node->prev = (p); \
            _node->next = (n); \
        } \
        \
        _node; \
    CELP_EXPR_END

#define _celp_ll_reset(ll) \
    CELP_STMT_START \
        (ll)->head = NULL; \
        (ll)->tail = NULL; \
        (ll)->count = 0; \
    CELP_STMT_END

#define _celp_ll_init(ll, err) \
    CELP_STMT_START \
        _celp_stmt_init_clean((err), ll_init); \
        \
        _celp_ll_reset((ll)); \
        _lln_data_t((ll)) _x_null = {0}; \
        \
        (ll)->head = _celp_ll_create_node((ll), _x_null, NULL, NULL, _celp_err); \
        _celp_propogate_clean(ll_init); \
        \
        (ll)->tail = _celp_ll_create_node((ll), _x_null, NULL, NULL, _celp_err); \
        _celp_propogate_clean(ll_init); \
        \
        (ll)->head->next = (ll)->tail; \
        (ll)->tail->prev = (ll)->head; \
        \
        _celp_clean(ll_init) { \
            CELP_FREE((ll)->head); \
            CELP_FREE((ll)->tail); \
            _celp_ll_reset((ll)); \
        } \
        _celp_stmt_end(ll_init); \
    CELP_STMT_END

#define _celp_ll_foreach(ll, iter) \
    for (_lln_t((ll)) iter = (ll)->head->next; \
        iter != (ll)->tail; \
        iter = iter->next)

#define _celp_ll_get_first(ll, err) \
    CELP_EXPR_START \
        _celp_expr_init(_lln_data_t((ll)), (err), ll_get_first); \
        _celp_require((ll)->count > 0, CELP_ERR_EMPTY, ll_get_first); \
        \
        _celp_return = (ll)->head->next->data; \
        \
        _celp_expr_return(ll_get_first); \
    CELP_EXPR_END

#define _celp_ll_get_first_node(ll, err) \
    CELP_EXPR_START \
        _celp_expr_init(_lln_t((ll)), (err), ll_get_first_node); \
        _celp_require((ll)->count > 0, CELP_ERR_EMPTY, ll_get_first_node); \
        \
        _celp_return = (ll)->head->next; \
        \
        _celp_expr_return(ll_get_first_node); \
    CELP_EXPR_END

#define _celp_ll_get_last(ll, err) \
    CELP_EXPR_START \
        _celp_expr_init(_lln_data_t((ll)), (err), ll_get_last); \
        _celp_require((ll)->count > 0, CELP_ERR_EMPTY, ll_get_last); \
        \
        _celp_return = (ll)->tail->prev->data; \
        \
        _celp_expr_return(ll_get_last); \
    CELP_EXPR_END

#define _celp_ll_get_last_node(ll, err) \
    CELP_EXPR_START \
        _celp_expr_init(_lln_t((ll)), (err), ll_get_last_node); \
        _celp_require((ll)->count > 0, CELP_ERR_EMPTY, ll_get_last_node); \
        \
        _celp_return = (ll)->tail->prev; \
        \
        _celp_expr_return(ll_get_last_node); \
    CELP_EXPR_END

#define _celp_ll_get_node_at(ll, i, err, out) \
    CELP_STMT_START \
        *(out) = NULL; \
        _celp_err_clear((err)); \
        \
        if ((i) >= (ll)->count) { \
            _celp_err_raise((err), CELP_ERR_OOB, ll_get_node_at); \
            break; \
        } \
        _lln_t((ll)) _curr = (ll)->head->next; \
        for (celp_usize _i = 0; _i < (i); _i++) { \
            _curr = _curr->next; \
        } \
        *(out) = _curr; \
     CELP_STMT_END

#define _celp_ll_get_at_index(ll, i, err) \
    CELP_EXPR_START \
        _celp_expr_init(_lln_data_t((ll)), (err), ll_get_at_index); \
        _lln_t((ll)) _node = NULL; \
        \
        _celp_ll_get_node_at((ll), (i), _celp_err, &_node); \
        _celp_propogate(ll_get_at_index); \
        \
        _celp_return = _node->data; \
        \
        _celp_expr_return(ll_get_at_index); \
     CELP_EXPR_END

#define _celp_ll_get_at_index_node(ll, i, err) \
    CELP_EXPR_START \
        _celp_expr_init(_lln_t((ll)), (err), ll_get_at_index_node); \
        \
        _lln_t((ll)) _node = NULL; \
        _celp_ll_get_node_at((ll), (i), _celp_err, &_node); \
        _celp_propogate(ll_get_at_index_node); \
        \
        _celp_return = _node; \
        \
        _celp_expr_return(ll_get_at_index_node); \
     CELP_EXPR_END

#define _celp_ll_add_after(ll, x, n, err) \
    CELP_STMT_START \
        _celp_stmt_init((err), ll_add_after); \
        _celp_require((n) != (ll)->tail, CELP_ERR_ARG, ll_add_after); \
        \
        _lln_t((ll)) _node = \
            _celp_ll_create_node((ll), (x), (n), (n)->next, _celp_err); \
        _celp_propogate(ll_add_after); \
        \
        _node->prev->next = _node; \
        _node->next->prev = _node; \
        (ll)->count++; \
        \
        _celp_stmt_end(ll_add_after); \
    CELP_STMT_END

#define _celp_ll_add_first(ll, x, err) \
    CELP_STMT_START \
        _celp_stmt_init((err), ll_add_first); \
        \
        _celp_ll_add_after((ll), (x), (ll)->head, _celp_err); \
        _celp_propogate(ll_add_first); \
        \
        _celp_stmt_end(ll_add_first); \
    CELP_STMT_END

#define _celp_ll_add_last(ll, x, err) \
    CELP_STMT_START \
        _celp_stmt_init((err), ll_add_last); \
        \
        _celp_ll_add_after((ll), (x), (ll)->tail->prev, _celp_err); \
        _celp_propogate(ll_add_last); \
        \
        _celp_stmt_end(ll_add_last); \
    CELP_STMT_END

#define _celp_ll_remove_first(ll, err) \
    CELP_EXPR_START \
        _celp_expr_init(_lln_data_t((ll)), (err), ll_remove_first); \
        _celp_require((ll)->count > 0, CELP_ERR_EMPTY, ll_remove_first); \
        \
        _lln_t((ll)) _to_remove = (ll)->head->next; \
        _celp_return = _to_remove->data; \
        (ll)->head->next->next->prev = (ll)->head; \
        (ll)->head->next = (ll)->head->next->next; \
        CELP_FREE(_to_remove); \
        (ll)->count--; \
        \
        _celp_expr_return(ll_remove_first); \
    CELP_EXPR_END

#define _celp_ll_remove_last(ll, err) \
    CELP_EXPR_START \
        _celp_expr_init(_lln_data_t((ll)), (err), ll_remove_last); \
        _celp_require((ll)->count > 0, CELP_ERR_EMPTY, ll_remove_last); \
        \
        typeof((ll)->tail) _to_remove = (ll)->tail->prev; \
        _celp_return = _to_remove->data; \
        (ll)->tail->prev->prev->next = (ll)->tail; \
        (ll)->tail->prev = (ll)->tail->prev->prev; \
        CELP_FREE(_to_remove); \
        (ll)->count--; \
        \
        _celp_expr_return(ll_remove_last); \
    CELP_EXPR_END

#define _celp_ll_remove_at_index(ll, i, err) \
    CELP_EXPR_START \
        _celp_expr_init(_lln_data_t((ll)), (err), ll_remove_at_index); \
        _celp_require((i) >= 0 && (i) < (ll)->count, CELP_ERR_OOB, ll_remove_at_index); \
        _celp_require((ll)->count > 0, CELP_ERR_EMPTY, ll_remove_at_index); \
        \
        _lln_t((ll)) _curr = _celp_ll_get_at_index_node((ll), (i), _celp_err);\
        _celp_propogate(ll_remove_at_index); \
        \
        _celp_return = _curr->data; \
        _curr->next->prev = _curr->prev; \
        _curr->prev->next = _curr->next; \
        CELP_FREE(_curr); \
        (ll)->count--; \
        \
        _celp_expr_return(ll_remove_at_index); \
    CELP_EXPR_END

#define celp_lln_exists(n) ((n) != NULL && \
                          !((n)->next == NULL && (n)->prev == NULL))

#define _celp_ll_remove_node(ll, n, err) \
    CELP_STMT_START \
        _celp_stmt_init((err), ll_remove_node); \
        _celp_require((ll)->count > 0, CELP_ERR_EMPTY, ll_remove_node); \
        _celp_require(celp_lln_exists((n)), CELP_ERR_ARG, ll_remove_node); \
        \
        celp_bool _found = CELP_FALSE; \
        celp_ll_foreach((ll), _curr) { \
            if (_curr == (n)) { \
                _curr->next->prev = _curr->prev; \
                _curr->prev->next = _curr->next; \
                CELP_FREE(_curr); \
                (ll)->count--; \
                _found = CELP_TRUE; \
                break; \
            } \
        } \
        _celp_require(_found, CELP_ERR_MISSING, ll_remove_node); \
        \
        _celp_stmt_end(ll_remove_node); \
    CELP_STMT_END

#define _celp_ll_free(ll, err) \
    CELP_STMT_START \
        _celp_stmt_init((err), ll_free); \
        _celp_require((ll) != NULL, CELP_ERR_ARG, ll_free); \
        \
        _lln_t((ll)) _curr = (ll)->head->next; \
        while (_curr != (ll)->tail) { \
            _lln_t((ll)) _next = _curr->next; \
            CELP_FREE(_curr); \
            _curr = _next; \
        } \
        CELP_FREE((ll)->head); \
        CELP_FREE((ll)->tail); \
        (ll)->head = NULL; \
        (ll)->tail = NULL; \
        (ll)->count = 0; \
        \
        _celp_stmt_end(ll_free); \
    CELP_STMT_END

/* <<<<<<<< celp linked list public api >>>>>>>> */
#define celp_ll_init(ll, ...) \
    _celp_ll_init((ll), _celp_err_arg(__VA_ARGS__))

#define celp_ll_is_empty(ll) ((ll)->count == 0)
#define celp_ll_foreach _celp_ll_foreach

#define celp_ll_get_first(ll, ...) \
    _celp_ll_get_first((ll), _celp_err_arg(__VA_ARGS__))

#define celp_ll_get_first_node(ll, ...) \
    _celp_ll_get_first_node((ll), _celp_err_arg(__VA_ARGS__))

#define celp_ll_get_last(ll, ...) \
    _celp_ll_get_last((ll), _celp_err_arg(__VA_ARGS__))

#define celp_ll_get_last_node(ll, ...) \
    _celp_ll_get_last_node((ll), _celp_err_arg(__VA_ARGS__))

#define celp_ll_get_at_index(ll, i, ...) \
    _celp_ll_get_at_index((ll), (i), _celp_err_arg(__VA_ARGS__))

#define celp_ll_get_at_index_node(ll, i, ...) \
    _celp_ll_get_at_index_node((ll), (i), _celp_err_arg(__VA_ARGS__))

#define celp_ll_add_after(ll, x, n, ...) \
    _celp_ll_add_after((ll), (x), (n), _celp_err_arg(__VA_ARGS__))

#define celp_ll_add_first(ll, x, ...) \
    _celp_ll_add_first((ll), (x), _celp_err_arg(__VA_ARGS__))

#define celp_ll_add_last(ll, x, ...) \
    _celp_ll_add_last((ll), (x), _celp_err_arg(__VA_ARGS__))

#define celp_ll_add celp_ll_add_last

#define celp_ll_remove_first(ll, ...) \
    _celp_ll_remove_first((ll), _celp_err_arg(__VA_ARGS__))

#define celp_ll_remove_last(ll, ...) \
    _celp_ll_remove_last((ll), _celp_err_arg(__VA_ARGS__))

#define celp_ll_remove_at_index(ll, i, ...) \
    _celp_ll_remove_at_index((ll), (i), _celp_err_arg(__VA_ARGS__))

#define celp_ll_remove_node(ll, n, ...) \
    _celp_ll_remove_node((ll), (n), _celp_err_arg(__VA_ARGS__))

#define celp_ll_free(ll, ...) \
    _celp_ll_free((ll), _celp_err_arg(__VA_ARGS__))


/* celp links */

typedef struct celp_link_s {
    struct celp_link_s *prev;
    struct celp_link_s *next;
} celp_link_t;

typedef struct celp_links_s {
    celp_link_t head;
    celp_link_t tail;
    celp_usize count;
} celp_links_t;

#define celp_link_part_of(link, T, member) \
    ((T *)((celp_charp)(link) - offsetof(T, member)))

CELP_DEF void celp_links_init(celp_links_t *links);
CELP_DEF void celp_links_add(celp_links_t *links, celp_link_t *link);
CELP_DEF void celp_links_unlink(celp_links_t *links, celp_link_t *link);

#define celp_links_foreach(links, iter) \
    for (celp_link_t *(iter) = (links)->head.next; \
         (iter) != &(links)->tail; \
         (iter) = (iter)->next)

/* celp hash map implementation */
/*
 * Generic hash map implementation (celp_map). The map is made up of a few 
 * components:
 *     kv: key value pair, user defines type for both.
 *     buckets: a linked list of kv pairs.
 *     map: the hashmap, which contains X buckets, a count and a capacity
 *
 * Within the initialization macro (celp_map(kT, vT)), we dynamically define
 * both kv and map types. Also, we must generate a linked list with type
 * kv(kT, vT) to be used for our buckets within the hashmap.
 *
 * The hashing function itself isn't very flexible and is designed for integers
 * if I'm not mistaken so it will either need to be updated or I will need to 
 * look into some type defined hashing.
 *
 * The general flow of all of these function is generate the hash for a given
 * key, check at that hash to see if the key already exists, perform some 
 * operation based on this..
 *
 * TODO: realloc and rehash after certain size
 * TODO: update hashing func
 */
#define _map(kT, vT) CELP_CATTT(CELP_CAT(celp_map_, kT), _, vT)
#define celp_map_t(kT, vT) CELP_TYPE(_map(kT, vT))
#define celp_map_s(kT, vT) CELP_STRUCT(_map(kT, vT))

#define _kv(kT, vT)  CELP_CATTT(CELP_CAT(celp_kv_, kT), _, vT) 
#define celp_kv_t(kT, vT)  CELP_TYPE(_kv(kT, vT)) 
#define celp_kv_s(kT, vT)  CELP_STRUCT(_kv(kT, vT)) 

#define celp_map(kT, vT) \
    typedef struct celp_kv_s(kT, vT) { \
        kT key; \
        vT value; \
    } celp_kv_t(kT, vT); \
    \
    celp_ll(celp_kv_t(kT, vT)); \
    celp_da(celp_ll_t(celp_kv_t(kT, vT))); \
    \
    typedef struct celp_map_s(kT, vT) { \
        /* disgusting.. */ \
        celp_da_t(celp_ll_t(celp_kv_t(kT, vT))) buckets; \
        celp_usize count; \
    }  celp_map_t(kT, vT);

#define CELP_MAP_INITIAL_CAPACITY 64

#define _map_bucket_t(map)      typeof(*(map)->buckets.items) //ll
#define _map_bucket_node_t(map) typeof((map)->buckets.items[0].head) //lln
#define _map_kv_t(map)          typeof((map)->buckets.items[_h].head->data)
#define _map_k_t(map)           typeof((map)->buckets.items[0].head->data.key)
#define _map_v_t(map)           typeof((map)->buckets.items[0].head->data.value)

#define _celp_map_clear(map) \
    CELP_STMT_START\
        _celp_da_clear(&(map)->buckets); \
        (map)->count = 0; \
    CELP_STMT_END

#define _celp_map_init(map, err) \
    CELP_STMT_START \
        _celp_stmt_init_clean((err), map_init); \
        \
        (map)->buckets.capacity = CELP_MAP_INITIAL_CAPACITY; \
        _celp_da_clear(&(map)->buckets); \
        celp_usize _i = 0; \
        \
        _celp_da_resize(&(map)->buckets, \
                        CELP_MAP_INITIAL_CAPACITY, \
                        _celp_err); \
        _celp_propogate_clean(map_init); \
        \
        celp_da_foreach(&(map)->buckets, _b) { \
            _celp_ll_init(_b, _celp_err); \
            _celp_propogate_clean(map_init); \
            _i++; \
        } \
        \
        _celp_clean(map_init) { \
            for (celp_usize _j = 0; _j < _i; _j++) { \
                _celp_ll_free(&((map)->buckets.items[_j]), NULL); \
            } \
            _celp_da_free(&(map)->buckets, NULL); \
            _celp_map_clear((map)); \
        } \
        _celp_stmt_end(map_init); \
    CELP_STMT_END

#define _celp_map_get_hash(map, k) \
    CELP_EXPR_START \
        const unsigned char* _k_bytes = (const unsigned char*)&(k); \
        celp_u32 _h = CELP_HASH(_k_bytes, \
                      sizeof((k))) % (map)->buckets.count; \
        _h; \
     CELP_EXPR_END

/*returns the hashed bucket, and whether or not the key was found */
#define _celp_map_find_k(map, k, hash, out, err) \
    CELP_STMT_START \
        _celp_err_clear((err)); \
        \
        *(out) = NULL; \
        if ((map)->buckets.count == 0) { \
            _celp_err_raise((err), CELP_ERR_ARG, map_find_k); \
            break; \
        } \
        /* celp_bool _found = CELP_FALSE; */ \
        _celp_ll_foreach(&(map)->buckets.items[(hash)], _bucket) {\
            if (CELP_COMP(_bucket->data.key, (k)) == 0) { \
                *(out) = _bucket; \
                /* _found = CELP_TRUE; */ \
                break; \
            } \
        } \
        /* maybe should make a CELP_WARN for this sort of stuff */ \
        /* if (!_found) CELP_TRACE(0, "didnt find the node within the bucket..."); */ \
    CELP_STMT_END

#define _celp_map_insert(map, k, v, err) \
    CELP_STMT_START \
        _celp_stmt_init((err), map_insert); \
        \
        _map_k_t((map)) _k = (k); \
        celp_u32 _h = _celp_map_get_hash((map), _k); \
        _map_bucket_node_t((map)) _node; \
        _celp_map_find_k((map), _k, _h, &_node, _celp_err); \
        _celp_propogate(map_insert); \
        \
        if (_node != NULL) { \
            _node->data.value = (v); \
        } else { \
            _map_kv_t((map)) _kv = \
                { .key = (_k), .value = (v) }; \
            \
            _celp_ll_add_last(&((map)->buckets.items[_h]), _kv, _celp_err); \
            _celp_propogate(map_insert); \
            \
            (map)->count++; \
        } \
        _celp_stmt_end(map_insert); \
    CELP_STMT_END

// assumes the value can be incremented
// if the key isnt already in the map it assigns value 1
#define _celp_map_increment(map, k, err) \
    CELP_STMT_START \
        _celp_stmt_init((err), map_increment); \
        \
        _map_k_t((map)) _k = (k); \
        celp_u32 _h = _celp_map_get_hash((map), _k); \
        _map_bucket_node_t((map)) _node; \
        _celp_map_find_k((map), _k, _h, &_node, _celp_err); \
        _celp_propogate(map_increment); \
        \
        if (_node != NULL) { \
            _node->data.value++; \
        } else { \
            typeof((map)->buckets.items[_h].head->data) _kv = \
                { .key = (_k), .value = 1 }; \
            \
            _celp_ll_add_last(&((map)->buckets.items[_h]), _kv, _celp_err); \
            _celp_propogate(map_increment); \
            \
            (map)->count++; \
        } \
        _celp_stmt_end(map_increment); \
    CELP_STMT_END

#define _celp_map_contains(map, k, err) \
    CELP_EXPR_START \
        _celp_expr_init(celp_bool, (err), map_contains); \
        _celp_require((map)->buckets.capacity > 0, \
                      CELP_ERR_EMPTY, map_contains); \
        \
        _map_k_t((map)) _k = (k); \
        celp_u32 _h = _celp_map_get_hash((map), _k); \
        _map_bucket_node_t((map)) _node; \
        _celp_map_find_k((map), _k, _h, &_node, _celp_err); \
        _celp_propogate(map_contains); \
        \
        _celp_return = (_node != NULL); \
        \
        _celp_expr_return(map_contains); \
    CELP_EXPR_END

#define _celp_map_get(map, k, dval, err) \
    CELP_EXPR_START \
        _celp_expr_init(typeof((dval)), (err), map_get); \
        \
        _map_k_t((map)) _k = (k); \
        celp_u32 _h = _celp_map_get_hash((map), _k); \
        _map_bucket_node_t((map)) _node; \
        \
        _celp_map_find_k((map), _k, _h, &_node, _celp_err); \
        _celp_propogate(map_get); \
        \
        if (_node != NULL) { \
            _celp_return = _node->data.value; \
        } else { \
            _celp_return = (dval); \
        } \
        _celp_expr_return( map_get); \
    CELP_EXPR_END

#define _celp_map_remove(map, k, err) \
    CELP_EXPR_START \
        _celp_expr_init(_map_v_t((map)), (err), map_remove); \
        _celp_require((map)->count > 0, CELP_ERR_EMPTY, map_remove); \
        \
        _map_k_t((map)) _k = (k); \
        celp_u32 _h = _celp_map_get_hash((map), _k); \
        _map_bucket_node_t((map)) _node; \
        _celp_map_find_k((map), _k, _h, &_node, _celp_err); \
        _celp_propogate(map_remove); \
        \
        if (_node != NULL) { \
            _celp_return = _node->data.value; \
            _celp_ll_remove_node(&((map)->buckets.items[_h]), \
                                 _node, _celp_err); \
            _celp_propogate(map_remove); \
            (map)->count--; \
        } \
        _celp_expr_return(map_remove); \
    CELP_EXPR_END

#define _celp_map_free(map, err) \
    CELP_STMT_START \
        _celp_stmt_init((err), map_free); \
        _celp_require((map) != NULL, CELP_ERR_ARG, map_free); \
        \
        celp_da_foreach(&(map)->buckets, _b) { \
            _celp_ll_free(_b, _celp_err); \
            _celp_propogate(map_free); \
        } \
        _celp_da_free(&(map)->buckets, NULL); \
        _celp_map_clear((map)); \
        \
        _celp_stmt_end(map_free); \
    CELP_STMT_END

/* <<<<<<<< celp hash map public api >>>>>>>> */
#define celp_map_is_empty(map) ((map)->count == 0)

#define celp_map_init(map, ...) \
    _celp_map_init((map), _celp_err_arg(__VA_ARGS__))

#define celp_map_insert(map, k, v, ...) \
    _celp_map_insert((map), (k), (v), _celp_err_arg(__VA_ARGS__))

#define celp_map_increment(map, k, ...) \
    _celp_map_increment((map), (k), _celp_err_arg(__VA_ARGS__))

#define celp_map_contains(map, k, ...) \
    _celp_map_contains((map), (k), _celp_err_arg(__VA_ARGS__))

#define celp_map_get(map, k, dval, ...) \
    _celp_map_get((map), (k), (dval), _celp_err_arg(__VA_ARGS__))

#define celp_map_remove(map, k, ...) \
    _celp_map_remove((map), (k), _celp_err_arg(__VA_ARGS__))

#define celp_map_free(map, ...) \
    _celp_map_free((map), _celp_err_arg(__VA_ARGS__))

#define celp_map_foreach(map, iter) \
    celp_da_foreach(&(map)->buckets, _b) \
        celp_ll_foreach(_b, iter)

#define celp_map_info(map) \
    CELP_STMT_START \
        CELP_INFO("Map at: %p, Capacity: %zu, Count: %zu", \
             (map), (map)->buckets.capacity, (map)->count); \
    CELP_STMT_END


/* celp string */
celp_da(char);
typedef celp_da_char_t celp_str_t;

CELP_DEF_SI celp_bool 
_celp_str_eq_raw(celp_ccharp a, celp_usize a_count,
                 celp_ccharp b, celp_usize b_count)
{
    return a_count == b_count && memcmp(a, b, a_count) == 0;
}

CELP_DEF_SI celp_bool 
_celp_str_eq_str(const celp_str_t *a, const celp_str_t *b)
{
    return _celp_str_eq_raw(a->items, a->count, b->items, b->count);
}

CELP_DEF_SI celp_bool 
_celp_str_eq_cstr(const celp_str_t *a, celp_ccharp b)
{
    return _celp_str_eq_raw(a->items, a->count, b, strlen(b));
}

#define celp_str_eq(a, b) \
    _Generic((b), \
        celp_str_t:       _celp_str_eq_str, \
        celp_ccharp: _celp_str_eq_cstr, \
        celp_charp :      _celp_str_eq_cstr \
    )((a), (b))

CELP_DEF celp_str_t _celp_str(celp_ccharp chars, celp_err_t *err);
#define celp_str(chars, ...) \
    _celp_str((chars), _celp_err_arg(__VA_ARGS__))

#define celp_str_init(str) _celp_da_clear((str))

CELP_DEF void _celp_str_append_n(celp_str_t *str,
                                 celp_ccharp c,
                                 celp_usize n,
                                 celp_err_t *err);
#define celp_str_append_n(str, c, n, ...) \
    _celp_str_append_n((str), (c), (n), _celp_err_arg(__VA_ARGS__))

CELP_DEF void _celp_str_append(celp_str_t *str,
                               celp_ccharp c,
                               celp_err_t *err);
#define celp_str_append(str, c, ...) \
    _celp_str_append((str), (c), _celp_err_arg(__VA_ARGS__))

CELP_DEF celp_str_t _celp_str_file(celp_ccharp path, celp_err_t *err);
#define celp_str_file(path, ...) \
    _celp_str_file((path), _celp_err_arg(__VA_ARGS__))

#define celp_str_free(str, err) celp_da_free((str), (err))

/* celp string view */
typedef struct celp_strv_s {
    celp_ccharp items;
    celp_usize count;
} celp_strv_t;

CELP_DEF_SI celp_bool 
_celp_strv_eq_strv(const celp_strv_t a, const celp_strv_t b)
{
    return _celp_str_eq_raw(a.items, a.count, b.items, b.count);
}

CELP_DEF_SI celp_bool 
_celp_strv_eq_cstr(const celp_strv_t a, celp_ccharp b)
{
    return _celp_str_eq_raw(a.items, a.count, b, strlen(b));
}

#define celp_strv_eq(a, b) \
    _Generic((b), \
        celp_strv_t:      _celp_strv_eq_strv, \
        celp_ccharp: _celp_strv_eq_cstr, \
        celp_charp :      _celp_strv_eq_cstr \
    )((a), (b))

CELP_DEF celp_strv_t celp_strv_cstr_n(celp_ccharp c, celp_usize n);
CELP_DEF celp_strv_t celp_strv_cstr(celp_ccharp c);
CELP_DEF celp_strv_t celp_strv(const celp_str_t *str);
CELP_DEF celp_strv_t celp_strv_n(const celp_str_t *str, celp_usize n);
CELP_DEF celp_strv_t celp_strv_slice(const celp_str_t *str,
                                     celp_usize start,
                                     celp_usize n);
CELP_DEF void celp_strv_print(celp_strv_t view);

/* celp arena allocator */
typedef struct celp_region_s {
    void *buffer;
    celp_usize offset;
    celp_usize capacity;
    celp_link_t link;
} celp_region_t;

typedef celp_links_t celp_arena_t;

CELP_DEF celp_arena_t *_celp_arena_create(celp_usize size, celp_err_t *err);
#define celp_arena_create(s, ...) \
    _celp_arena_create((s), _celp_err_arg(__VA_ARGS__))

CELP_DEF void celp_arena_free(celp_arena_t *arena);

CELP_DEF void *_celp_arena_alloc(celp_arena_t *arena,
                                 celp_usize size,
                                 celp_err_t *err);
#define celp_arena_alloc(arena, s, ...) \
    _celp_arena_alloc((arena), (s), _celp_err_arg(__VA_ARGS__))

#define CELP_REGION_FIND(a) \
    (celp_link_part_of((a)->tail.prev, celp_region_t, link))

CELP_DEF_SI void
celp_arena_reset(celp_arena_t *arena)
{
    celp_links_foreach(arena, rlink) {
        celp_region_t *region = celp_link_part_of(rlink, celp_region_t, link);
        region->offset = 0;
    }
}

/* Testing */
#ifdef CELP_TEST

#define CELP_EXPECT(cond) \
    CELP_STMT_START \
        celp_test_assertions++; \
        if (!(cond)) { \
            celp_test_result = CELP_TEST_RESULT_FAIL; \
            celp_test_result_worst = CELP_TEST_RESULT_FAIL; \
            celp_log(0, _CELP_LOG_ERROR, \
                     __FILE__, __FUNCTION__, __LINE__, \
                     stderr, NULL, 0, \
                    "[FAILURE] ", "(%s)\n", #cond); \
        } \
    CELP_STMT_END

#define CELP_EXPECT_EQ(x, y)  CELP_EXPECT((x) == (y))
#define CELP_EXPECT_NEQ(x, y) CELP_EXPECT((x) != (y))


/* forceful expect */
#define CELP_EXPECTF(cond) \
    CELP_STMT_START \
        CELP_EXPECT(cond); \
        if (celp_test_result == CELP_TEST_RESULT_FAIL) { \
            exit(1); \
        } \
    CELP_STMT_END

#define CELP_EXPECTF_EQ(x, y)  CELP_EXPECTF((x) == (y))
#define CELP_EXPECTF_NEQ(x, y) CELP_EXPECTF((x) != (y))


// can use this as a return type from a test func
typedef enum celp_test_result_e {
    CELP_TEST_RESULT_PASS,
    CELP_TEST_RESULT_FAIL,
} celp_test_result_t;

static celp_test_result_t celp_test_result = CELP_TEST_RESULT_PASS;
static celp_test_result_t celp_test_result_worst = CELP_TEST_RESULT_PASS;
static celp_u32 celp_test_runs = 0;
static celp_u32 celp_test_passes = 0;
static celp_u32 celp_test_fails = 0;
static celp_u32 celp_test_assertions = 0;

typedef struct celp_testcase_s {
    celp_charp name;
    void (*testcase)(void);
    celp_test_result_t result;
    celp_link_t link;
} celp_testcase_t;

typedef struct celp_test_suite_s {
    //struct celp_test_suite_s *suites;
    celp_charp name;
    void (*setup)(void);
    void (*teardown)(void);
    celp_links_t tests;
} celp_test_suite_t;

#define CELP_TESTCASE(t)      void _celp_testcase_##t(void)
#define CELP_TEST_SETUP(s)    void _celp_test_setup_##s(void)
#define CELP_TEST_TEARDOWN(t) void _celp_test_teardown_##t(void)

#define CELP_TEST_SUITE_START(s) \
    CELP_DEF_SI celp_test_suite_t \
    *_celp_test_suite_##s##_func() { \
        celp_test_suite_t *_celp_test_suite_##s = \
            CELP_MALLOC(sizeof(celp_test_suite_t)); \
        _celp_test_suite_##s->name = #s; \
        _celp_test_suite_##s->setup = NULL; \
        _celp_test_suite_##s->teardown = NULL; \
        celp_links_init(&_celp_test_suite_##s->tests); \
        
#define CELP_TEST_SUITE_ADD_SETUP(s, t) \
        _celp_test_suite_##s->setup = &(_celp_test_setup_##t);

#define CELP_TEST_SUITE_ADD_TEARDOWN(s, t) \
        _celp_test_suite_##s->teardown = &(_celp_test_teardown_##t);

#define CELP_TEST_SUITE_ADD_TEST(s, t) \
        static celp_testcase_t _##t = {\
            .name = #t, \
            .testcase = &_celp_testcase_##t, \
            .result = CELP_TEST_RESULT_PASS, \
        }; \
        celp_links_add(&_celp_test_suite_##s->tests, &_##t.link);

#define CELP_TEST_SUITE_END(s) \
        return _celp_test_suite_##s; \
    }

#define CELP_TEST_SUITE_RUN(s) \
    celp_test_suite_t *_celp_test_suite_##s = \
        _celp_test_suite_##s##_func(); \
    if (_celp_test_suite_##s->setup) \
        _celp_test_suite_##s->setup(); \
    celp_links_foreach(&_celp_test_suite_##s->tests, _celp_test_link) { \
        celp_testcase_t *_celp_test = celp_link_part_of(_celp_test_link, \
                                                        celp_testcase_t, \
                                                        link); \
        celp_test_result = CELP_TEST_RESULT_PASS; \
        _celp_test->testcase(); \
        celp_test_runs++; \
        _celp_test->result = celp_test_result; \
        (_celp_test->result==CELP_TEST_RESULT_FAIL) ? \
            celp_test_fails++ : celp_test_passes++; \
    } \
    if (_celp_test_suite_##s->teardown) \
        _celp_test_suite_##s->teardown(); \

#define CELP_TEST_SUITE_REPORT(s) \
    celp_log(0, CELP_LOG_INFO, \
             "[TEST_SUITE] ", "%s", _celp_test_suite_##s->name); \
    celp_links_foreach(&_celp_test_suite_##s->tests, _celp_test_link) { \
        celp_testcase_t *_celp_test = celp_link_part_of(_celp_test_link, \
                                                        celp_testcase_t, \
                                                        link); \
        celp_log(0, CELP_LOG_INFO, \
                "\t[TESTCASE] ", "%s %s", _celp_test->name, \
                (_celp_test->result==CELP_TEST_RESULT_FAIL) ? \
                "[FAIL]" : "[PASS]"); \
    } \
    celp_log(0, CELP_LOG_INFO, \
            "[REPORT] ", "RUNS: %d - PASSED: %d - FAILED: %d" \
            " - ASSERTIONS: %d\n", \
            celp_test_runs, celp_test_passes, celp_test_fails, \
            celp_test_assertions); \

#define CELP_TEST_SUITE_DESTROY(s) \
    CELP_FREE(_celp_test_suite_##s); \

#endif //CELP_TEST
       

/* profiling */
#ifdef CELP_PROFILE

typedef struct celp_profile_time_s {
    celp_f64    time;
    celp_ccharp suffix;
} celp_profile_time_t;

#define CELP_PROFILE_TIME_S  "s"
#define CELP_PROFILE_TIME_MS "ms"
#define CELP_PROFILE_TIME_NS "ns"

celp_map(celp_charp, celp_f64);
celp_map(celp_charp, celp_profile_time_t);

#define celp_profile_counter_t celp_map_t(celp_charp, celp_f64)
#define celp_profile_timer_t   celp_map_t(celp_charp, celp_profile_time_t)

typedef struct celp_profile_s {
    celp_ccharp name;
    struct celp_profile_s *parent;

    struct {
        celp_time_t            last;
        celp_time_t            elapsed;
        celp_profile_counter_t count_map;
        celp_profile_timer_t   time_map;
    } stats;
} celp_profile_t;

typedef celp_profile_t* celp_profile_p_t;
celp_da(celp_profile_p_t);
#define celp_profiler_t celp_da_t(celp_profile_p_t)
static celp_profiler_t celp_profiler;

#define _celp_count_map(p) \
    _celp_profile_##p.stats.count_map

#define _celp_time_map(p) \
    _celp_profile_##p.stats.time_map

#define CELP_PROFILE_CREATE(p, par) \
   static celp_profile_t _celp_profile_##p = { \
        .name = #p, \
        .parent = (par), \
    }; \
    _celp_map_init(&_celp_count_map(p), NULL); \
    _celp_map_init(&_celp_time_map(p), NULL); \
    _celp_da_append(&celp_profiler, &_celp_profile_##p, NULL); \

#define CELP_PROFILE_PARENT_SET(p, par) \
    CELP_STMT_START \
        _celp_profile_##p.parent = (par); \
    CELP_STMT_END

#define CELP_PROFILE_GET(name) \
    (&_celp_profile_##name)

#define CELP_PROFILE_PARENT(par) CELP_PROFILE_GET(par)

#define CELP_PROFILE_START(p) \
    CELP_STMT_START \
        _celp_profile_##p.stats.last = celp_time_now(); \
        _celp_profile_##p.stats.elapsed = 0; \
    CELP_STMT_END

#define CELP_PROFILE_ELAPSED(p) \
    _celp_profile_##p.stats.elapsed

#define CELP_PROFILE_COUNT_ADD(p, k) \
    CELP_STMT_START \
        _celp_map_increment(&_celp_count_map(p), #k, NULL); \
    CELP_STMT_END

#define CELP_PROFILE_COUNT_SET(p, k, v) \
    CELP_STMT_START \
        _celp_map_insert(&_celp_count_map(p), #k, (v), NULL); \
    CELP_STMT_END

#define CELP_PROFILE_COUNT_GET(p, k) \
    CELP_EXPR_START \
        _celp_map_get(&_celp_count_map(p), #k, 0, NULL); \
     CELP_EXPR_END

#define CELP_PROFILE_TIME_SET(p, k, t, s) \
    CELP_STMT_START \
        celp_profile_time_t _t = { \
            .time = (t), \
            .suffix = (s), \
        }; \
        _celp_map_insert(&_celp_time_map(p), #k, _t, NULL); \
    CELP_STMT_END

#define CELP_PROFILE_TIME_GET(p, k) \
    CELP_EXPR_START \
        celp_profile_time_t _t = _celp_map_get(&_celp_time_map(p), #k, 0, NULL); \
        \
        _t.time; \
    CELP_EXPR_END

#define CELP_PROFILE_END(p) \
    CELP_STMT_START \
        _celp_profile_##p.stats.elapsed += celp_time_now() - \
                                           _celp_profile_##p.stats.last; \
    CELP_STMT_END

#define _CELP_PROFILE_MAX_TABS 16

CELP_DEF_SI void
_celp_profile_report(celp_profile_t *profile, celp_u8 depth)
{
    char tab[_CELP_PROFILE_MAX_TABS];
    memset(tab, '\t', depth);
    tab[depth] = '\0';

    celp_log(0, CELP_LOG_INFO, "", 
            "%s[%s]",
             tab, profile->name);

    celp_map_foreach(&profile->stats.count_map, count) {
        celp_log(0, CELP_LOG_INFO, "", 
                 "\t%s%s: %.3f",
                 tab, count->data.key, count->data.value);
        }

    celp_map_foreach(&profile->stats.time_map, time) {
        celp_log(0, CELP_LOG_INFO, "", 
                 "\t%s%s: %f%s",
                 tab, time->data.key, time->data.value.time, time->data.value.suffix);
        }
    celp_log(0, CELP_LOG_INFO, "", ""); /*\n*/ 

    celp_da_foreach(&celp_profiler, p) {
        celp_profile_t *child = *p;
        if (child->parent == profile) {
            _celp_profile_report(child, depth+1);
        }
    }
}

#define CELP_PROFILE_REPORT(p) \
    _celp_profile_report(&_celp_profile_##p, 0)

#define CELP_PROFILE_FREE(p) \
    _celp_da_free(&celp_profiler, NULL); \
    _celp_map_free(&_celp_count_map(p), NULL); \
    _celp_map_free(&_celp_time_map(p), NULL); \

#endif //CELP_PROFILE

//math macros
#ifdef CELP_MATH
#include <math.h>

//to silence vector {{x, y, z}} warning
#if defined(__GNUC__) || defined(__clang__)
    #pragma GCC diagnostic push
    #pragma GCC diagnostic ignored "-Wmissing-braces"
#endif

/* Vector2 */
#define _v2(T) celp_v2_##T
#define celp_v2_s(T) CELP_STRUCT(_v2(T))
#define celp_v2_t(T) CELP_TYPE(_v2(T))

#define celp_v2(T) \
    typedef union celp_v2_s(T) { \
        struct { \
            T x, y; \
        }; \
        T vs[2]; \
    } celp_v2_t(T); 

#define celp_v2_add(v1, v2) \
CELP_EXPR_START \
    typeof((v1)) _v_out = { \
        .x = (v1).x + (v2).x, \
        .y = (v1).y + (v2).y \
    }; \
    _v_out; \
CELP_EXPR_END

#define celp_v2_sub(v1, v2) \
CELP_EXPR_START \
    typeof((v1)) _v_out = { \
        .x = (v1).x - (v2).x, \
        .y = (v1).y - (v2).y \
    }; \
    _v_out; \
CELP_EXPR_END

#define celp_v2_dot(v1, v2)   (((v1).x * (v2).x) + ((v1).y * (v2).y))

#define celp_v2_cross(v1, v2) (((v1).x * (v2).y) - ((v1).y * (v2).x))

#define celp_v2_scale(v, s) \
CELP_EXPR_START \
    typeof((v)) _v_out = { \
        .x = (v).x * (s), \
        .y = (v).y * (s) \
    }; \
    _v_out; \
CELP_EXPR_END

/* Vector3 */
#define _v3(T) celp_v3_##T
#define celp_v3_s(T) CELP_STRUCT(_v3(T))
#define celp_v3_t(T) CELP_TYPE(_v3(T))

#define celp_v3(T) \
    typedef union celp_v3_s(T) { \
        struct { \
            T x, y, z; \
        }; \
        T vs[3]; \
    } celp_v3_t(T);

#define celp_v3f_str(v) "{ %f, %f, %f }", (v).x, (v).y, (v).z

#define celp_v3_min(v1, v2) \
CELP_EXPR_START \
    typeof((v1)) _v_out = { \
        .x = CELP_MIN((v1).x, (v2).x), \
        .y = CELP_MIN((v1).y, (v2).y), \
        .z = CELP_MIN((v1).z, (v2).z), \
    }; \
    _v_out; \
 CELP_EXPR_END

#define celp_v3_max(v1, v2) \
CELP_EXPR_START \
    typeof((v1)) _v_out = { \
        .x = CELP_MAX((v1).x, (v2).x), \
        .y = CELP_MAX((v1).y, (v2).y), \
        .z = CELP_MAX((v1).z, (v2).z), \
    }; \
    _v_out; \
 CELP_EXPR_END


#define celp_v3_contains_neg(v) (v.x < 0 || v.y < 0 || v.z < 0)

#define celp_v3_is_empty(v) \
    ((v).x == 0 && \
     (v).y == 0 && \
     (v).z == 0)

#define celp_v3_contains_zero(v) \
    ((v).x == 0 || \
     (v).y == 0 || \
     (v).z == 0)

#define celp_v3_add(v1, v2) \
CELP_EXPR_START \
   typeof((v1)) _v_out = { \
       .x = (v1).x + (v2).x, \
       .y = (v1).y + (v2).y, \
       .z = (v1).z + (v2).z\
   }; \
   _v_out; \
CELP_EXPR_END

#define celp_v3_sub(v1, v2) \
CELP_EXPR_START \
    typeof((v1)) _v_out = { \
        .x = (v1).x - (v2).x, \
        .y = (v1).y - (v2).y, \
        .z = (v1).z - (v2).z\
    }; \
    _v_out; \
CELP_EXPR_END

#define celp_v3_mul(v1, v2) \
CELP_EXPR_START \
    typeof((v1)) _v_out = { \
        .x = (v1).x * (v2).x, \
        .y = (v1).y * (v2).y, \
        .z = (v1).z * (v2).z\
    }; \
    _v_out; \
CELP_EXPR_END

#define celp_v3_div(v1, v2) \
CELP_EXPR_START \
    CELP_ASSERT(!celp_v3_contains_zero((v2))); \
    typeof((v1)) _v_out = { \
        .x = (v1).x / (v2).x, \
        .y = (v1).y / (v2).y, \
        .z = (v1).z / (v2).z\
    }; \
    _v_out; \
CELP_EXPR_END

#define celp_v3_dot(v1, v2) \
CELP_EXPR_START \
    typeof((v1).x) _ret = ((v1).x * (v2).x) + \
                          ((v1).y * (v2).y) + \
                          ((v1).z * (v2).z);  \
    _ret; \
 CELP_EXPR_END

#define celp_v3_scale(v, s) \
CELP_EXPR_START \
    typeof((v)) _v_out = { \
        .x = (v).x * (s), \
        .y = (v).y * (s), \
        .z = (v).z * (s) \
    }; \
    _v_out; \
CELP_EXPR_END

#define celp_v3_cross(v1, v2) \
CELP_EXPR_START \
    typeof((v1)) _v_out = { \
        .x = ((v1).y * (v2).z) - ((v1).z * (v2).y), \
        .y = ((v1).z * (v2).x) - ((v1).x * (v2).z), \
        .z = ((v1).x * (v2).y) - ((v1).y * (v2).x) \
    }; \
    _v_out; \
CELP_EXPR_END

#define celp_v3_len(v) \
    sqrtf(celp_v3_dot((v), (v)))

#define celp_v3_norm(v) \
CELP_EXPR_START \
    typeof((v)) _v_out = {0}; \
    celp_f32 len = celp_v3_len((v));  \
    typeof((v)) _v_len = {len, len, len}; \
    _v_out = celp_v3_div((v), _v_len); \
    _v_out; \
CELP_EXPR_END

#define celp_v3_dist_sq(v1, v2) \
CELP_EXPR_START \
     typeof((v1).x) _ret = (((v2).x - (v1).x) * ((v2).x - (v1).x) + \
                            ((v2).y - (v1).y) * ((v2).y - (v1).y) + \
                            ((v2).z - (v1).z) * ((v2).z - (v1).z));  \
     \
     _ret; \
CELP_EXPR_END

#define celp_v3_dist(v1, v2) \
CELP_EXPR_START \
    typeof((v1).x) _ret = sqrtf(celp_v3_dist_sq((v1), (v2))); \
    _ret; \
 CELP_EXPR_END

/* Vector4 */
#define _v4(T) celp_v4_##T
#define celp_v4_t(T) CELP_TYPE(_v4(T))
#define celp_v4_s(T) CELP_STRUCT(_v4(T))

#define celp_v4(T) \
    typedef union celp_v4_s(T) { \
        struct { \
            T x, y, z, w; \
        }; \
        T vs[4]; \
    } celp_v4_t(T);

#define celp_v4f_str(v) "{ %f, %f, %f, %f }", (v).x, (v).y, (v).z, (v).w

#define celp_v4_is_empty(v) \
    ((v).x == 0 && \
     (v).y == 0 && \
     (v).z == 0 && \
     (v).w == 0)

#define celp_v4_contains_zero(v) \
    ((v).x == 0 || \
     (v).y == 0 || \
     (v).z == 0 || \
     (v).w == 0)

#define celp_v3_to_v4(v, T) \
CELP_EXPR_START \
    celp_v4_t(T) _v_out = {(v).x, (v).y, (v).z, 1}; \
    _v_out; \
CELP_EXPR_END

#define celp_v4_norm(v) \
CELP_EXPR_START \
    CELP_ASSERT((v).w != 0); \
    typeof((v)) _v_out = {(v).x/(v).w, (v).y/(v).w, \
                          (v).z/(v).w, (v).w/(v).w}; \
    _v_out; \
CELP_EXPR_END

#define celp_v4_to_v3(v, T) \
CELP_EXPR_START \
    celp_v3_t(T) _v_out = {(v).x, (v).y, (v).z}; \
    _v_out; \
CELP_EXPR_END

#define celp_v4_dot(v1, v2) \
CELP_EXPR_START \
    typeof((v1).x) _out = (((v1).x*(v2).x) + \
                           ((v1).y*(v2).y) + \
                           ((v1).z*(v2).z) + \
                           ((v1).w*(v2).w)); \
    _out; \
CELP_EXPR_END

/* Matrix4 */
#define _m4(T) celp_m4_##T
#define celp_m4_s(T) CELP_STRUCT(_m4(T))
#define celp_m4_t(T) CELP_TYPE(_m4(T))

#define celp_m4(T) \
    typedef struct celp_m4_s(T) { \
        T v[4][4]; \
    } celp_m4_t(T);

#define celp_m4_id {{   \
    {1, 0, 0, 0}, \
    {0, 1, 0, 0}, \
    {0, 0, 1, 0}, \
    {0, 0, 0, 1}}}

#define celp_m4_trans(t) {{       \
    {1, 0, 0, (t).x}, \
    {0, 1, 0, (t).y}, \
    {0, 0, 1, (t).z}, \
    {0, 0, 0,  1}}}

#define celp_m4_scale(s) {{  \
    {(s), 0, 0, 0},  \
    {0, (s), 0, 0},  \
    {0, 0, (s), 0},  \
    {0, 0, 0, 1}}}

#define celp_m4_scalev(s) {{ \
    {(s).x,   0,   0,  0},    \
    {  0, (s).y,   0,  0},    \
    {  0,   0, (s).z,  0},    \
    {  0,   0,   0,  1}}} 

#define celp_m4_rotx(a) {{   \
    {1,      0,       0, 0}, \
    {0, cos(a), -sin(a), 0}, \
    {0, sin(a),  cos(a), 0}, \
    {0,      0,       0, 1}}}

#define celp_m4_roty(a) {{   \
    { cos(a), 0, sin(a), 0}, \
    {      0, 1,      0, 0}, \
    {-sin(a), 0, cos(a), 0}, \
    {      0, 0,      0, 1}}}

#define celp_m4_rotz(a) {{   \
    {cos(a), -sin(a), 0, 0}, \
    {sin(a),  cos(a), 0, 0}, \
    {     0,       0, 1, 0}, \
    {     0,       0, 0, 1}}}


#define celp_m4_v4_mul(m, _v) \
CELP_EXPR_START \
    typeof((_v)) __v = (_v); \
    typeof(__v.x) _out[4] = {0}; \
    for (celp_u8 _row_idx = 0; _row_idx < 4; _row_idx++) { \
        typeof(__v) _row = {(m).v[_row_idx][0],  \
                            (m).v[_row_idx][1],  \
                            (m).v[_row_idx][2],  \
                            (m).v[_row_idx][3]}; \
        _out[_row_idx] = celp_v4_dot(_row, __v); \
    } \
    (typeof(__v)){_out[0], _out[1], _out[2], _out[3]}; \
CELP_EXPR_END

#define celp_m4_mul(m1, m2) \
CELP_EXPR_START \
    typeof((m1)) _out = {0}; \
    for (celp_u8 _i = 0; _i < 4; _i++) { \
        for (celp_u8 _j = 0; _j < 4; _j++) { \
        typeof((m1).v[0][0]) _sum = 0; \
        for (celp_u8 _k = 0; _k < 4; _k++) { \
            _sum += (m1).v[_i][_k] * (m2).v[_k][_j]; \
        } \
        _out.v[_i][_j] = _sum; \
        } \
    } \
    _out; \
CELP_EXPR_END

#define celp_v4_trans(v, t) \
    celp_m4_v4_mul(celp_m4_trans((t)), (v))

#define celp_v3_trans(v, t) \
    celp_v4_to_v3(celp_v4_trans(celp_v3_to_v4((v), typeof((v).x)), (t)), typeof((v).x))

#define celp_v4_scale(v, s) \
    celp_m4_v4_mul(celp_m4_scale((s)), (v))

#define celp_v4_scalev(v, s) \
    celp_m4_v4_mul(celp_m4_scalev((s)), (v))

#endif //CELP_MATH

#ifdef CELP_IMPLEMENTATION

/* celp arena*/
#define CELP_REGION_ALIGN 8

CELP_DEF_SI celp_usize 
_celp_region_align(celp_usize val, celp_usize align)
{
    /*
     * sort of larped this one up.. anyhow, esentially, align-1 produces a
     * binary with last 3 digits as 1: xxxxx111, then this can be used to 
     * NOT against the val + the NOT calculation, to round up to the
     * nearest multiple of 8, since all multiples of 8 in binary end with
     * xxxxx000..
     */
    return (val + align - 1) & ~(align - 1);
}

CELP_DEF_SI celp_region_t*
_celp_region_create(celp_usize size, celp_err_t *err)
{
    _celp_expr_init(celp_region_t*, err, region_create);

    celp_usize header = _celp_region_align(sizeof(celp_region_t), CELP_REGION_ALIGN);
    celp_region_t *region = CELP_MALLOC(header + size);
    _celp_require(region != NULL, CELP_ERR_ALLOC, region_create);

    region->buffer = (celp_u8 *)region + header;
    region->capacity = size;
    region->offset = 0;

    _celp_return = region;
    _celp_expr_returnf(region_create);
}


CELP_DEF celp_arena_t*
_celp_arena_create(celp_usize size, celp_err_t *err)
{
    _celp_expr_init_clean(celp_arena_t*, err, arena_create);

    celp_arena_t *arena = CELP_MALLOC(sizeof(celp_arena_t)); 
    _celp_require(arena != NULL, CELP_ERR_ALLOC, arena_create);

    celp_region_t *region = _celp_region_create(size, _celp_err);
    _celp_propogate_clean(arena_create);

    celp_links_init(arena);
    celp_links_add(arena, &region->link);

    _celp_return = arena;

    _celp_clean(arena_create) {
        if (arena != NULL) free(arena);
    }

    _celp_expr_returnf(arena_create);
}

CELP_DEF void
celp_arena_free(celp_arena_t *arena)
{
    celp_link_t *link = arena->head.next;

    while(link != &arena->tail) {
        celp_link_t *next = link->next;
        celp_region_t *region = celp_link_part_of(link, celp_region_t, link);
        CELP_FREE(region);
        link = next;
    }
    CELP_FREE(arena);
}

CELP_DEF void*
_celp_arena_alloc(celp_arena_t *arena, celp_usize size, celp_err_t *err)
{
    _celp_expr_init(void*, err, arena_alloc);

    celp_region_t *region = CELP_REGION_FIND(arena);
    celp_usize offset = _celp_region_align(region->offset, CELP_REGION_ALIGN);

    if (offset > region->capacity || size > region->capacity - offset) {
        celp_usize cap = CELP_MAX(region->capacity, size);
        region = _celp_region_create(cap, _celp_err);
        _celp_propogate(arena_alloc);

        region->offset = 0;
        celp_links_add(arena, &region->link);
    }
    void *ret = (celp_u8 *)region->buffer + offset;
    region->offset = size + offset;

    _celp_return = ret;
    _celp_expr_returnf(arena_alloc);
}

/* celp links */
CELP_DEF void 
celp_links_init(celp_links_t *links)
{
    links->head.prev = NULL;
    links->head.next = &links->tail;
    links->tail.next = NULL;
    links->tail.prev = &links->head;
    links->count = 0;
}

CELP_DEF void 
celp_links_add(celp_links_t *links, celp_link_t *link)
{
    link->prev = links->tail.prev;
    link->next = &links->tail;
    links->tail.prev->next = link;
    links->tail.prev = link;
    links->count++;
}

CELP_DEF void 
celp_links_unlink(celp_links_t *links, celp_link_t *link)
{
    link->prev->next = link->next;
    link->next->prev = link->prev;
    link->next = NULL;
    link->prev = NULL;
    links->count--;
}

// can't apply usual STRIP_PREFIX logic to these flags
// since theyre passed in through stdin theyre technically
// defined already, so to apply STREIP_PREFIX to these, we
// have to first check if the stripped version have been
// defined, then define the CELP equivalent which works on
// celp_log later on..
#ifdef LOG_MODE_ALL
    #define CELP_LOG_MODE_ALL   LOG_MODE_ALL
    #define CELP_LOG_MODE_INFO  LOG_MODE_INFO
    #define CELP_LOG_MODE_DEBUG LOG_MODE_DEBUG
    #define CELP_LOG_MODE_ERROR LOG_MODE_ERROR
    #define CELP_LOG_MODE_TRACE LOG_MODE_TRACE
#else
    #ifdef LOG_MODE_INFO
        #define CELP_LOG_MODE_INFO LOG_MODE_INFO
    #endif 

    #ifdef LOG_MODE_DEBUG
        #define CELP_LOG_MODE_DEBUG LOG_MODE_DEBUG
    #endif 

    #ifdef LOG_MODE_ERROR
        #define CELP_LOG_MODE_ERROR LOG_MODE_ERROR
    #endif 

    #ifdef LOG_MODE_TRACE
        #define CELP_LOG_MODE_TRACE LOG_MODE_TRACE
    #endif 
#endif //LOG_MODE_ALL 
       
#ifndef LOG_LEVEL
    #define LOG_LEVEL 0 
#endif //LOG_LEVEL
#define CELP_LOG_LEVEL LOG_LEVEL

CELP_DEF void 
celp_log(celp_u8 level,
         celp_log_t log,
         celp_ccharp file,
         celp_ccharp function,
         celp_u32 line,
         FILE *out, 
         celp_charp buff, /* optional if you want to log to a buffer */
         celp_u32 bufflen,
         celp_ccharp tag,
         const char* fmt_string,
         ...)
{
    if (level > CELP_LOG_LEVEL) return;
    va_list args;
    va_start(args, fmt_string); 
    char fmt_str_trace[1024];

    switch(log) {
        case _CELP_LOG_INFO:
            #ifndef CELP_LOG_MODE_INFO
                return;
            #endif //CELP_LOG_MODE_INFO
            goto end;
        case _CELP_LOG_ERROR:
            #ifdef CELP_LOG_MODE_ERROR
                goto prepend;
            #else
                return;
            #endif //CELP_LOG_MODE_ERROR
        case _CELP_LOG_DEBUG:
            #ifndef CELP_LOG_MODE_DEBUG
                return;
            #endif //CELP_LOG_MODE_DEBUG
            goto end;
        case _CELP_LOG_TRACE:
            #ifdef CELP_LOG_MODE_TRACE
                goto prepend;
            #else
                return;
            #endif //CELP_LOG_MODE_TRACE
        case CELP_LOG_NONE:
                goto prepend;
    }

prepend:
    snprintf(fmt_str_trace, 424, "%s:%s:%d\n\t",
             file, function, line);
    strncat(fmt_str_trace, fmt_string, 600);
    fmt_string = fmt_str_trace;
end:
    if (out) {
        fputs(tag, out);
        vfprintf(out, fmt_string, args); 
        fputc('\n', out);
    }
    if (buff) {
        vsnprintf(buff, bufflen, fmt_string, args);
    }
    va_end(args);
    return;
}

/* strings */

CELP_DEF celp_str_t
_celp_str(celp_ccharp chars, celp_err_t *err)
{
    _celp_expr_init(celp_str_t, err, str);

    celp_str_t str;
    _celp_da_clear(&str);
    celp_usize str_len = strlen(chars);

    _celp_da_reserve(&str, str_len + 1, _celp_err);
    _celp_propogate(str);

    memcpy(str.items, chars, str_len + 1); /*chars[str_len] = '\0'*/
    str.count = str_len;

    _celp_return = str;

    _celp_expr_returnf(str);
}


CELP_DEF void 
_celp_str_append_n(celp_str_t *str,
                   celp_ccharp c,
                   celp_usize n,
                   celp_err_t *err)
{
    _celp_stmt_init(err, str_append_n);

    celp_da_append_n(str, c, n, _celp_err);
    _celp_propogate(str_append_n);

    _celp_da_reserve(str, str->count + 1, _celp_err);
    _celp_propogate(str_append_n);

    str->items[str->count] = '\0';

    _celp_stmt_end(str_append_n);
}

CELP_DEF void 
_celp_str_append(celp_str_t *str,
                 celp_ccharp c,
                 celp_err_t *err)
{
    _celp_stmt_init(err, str_append);

    celp_str_append_n(str, c, strlen(c));
    _celp_propogate(str_append);

    _celp_stmt_end(str_append);
}

CELP_DEF celp_str_t 
_celp_str_file(celp_ccharp path, celp_err_t *err)
{
    _celp_expr_init_clean(celp_str_t, err, str_file);

    celp_str_t str = {0};
    FILE *f = fopen(path, "rb");
    _celp_require(f != NULL, CELP_ERR_FOPEN, str_file);

    _celp_require_clean(fseek(f, 0, SEEK_END) == 0,
                        CELP_ERR_FSEEK,
                        str_file);

    celp_usize fsize = (celp_usize)ftell(f);
    _celp_require_clean(fsize > 0,
                        CELP_ERR_FTELL,
                        str_file);

    _celp_require_clean(fseek(f, 0, SEEK_SET) == 0,
                        CELP_ERR_FSEEK,
                        str_file);

    celp_str_init(&str);
    _celp_da_reserve(&str, fsize + 1, _celp_err);
    _celp_propogate_clean(str_file);

    str.count = fread(str.items, 1, fsize, f);
    _celp_require_clean(str.count == fsize,
                        CELP_ERR_FREAD,
                        str_file);

    str.items[str.count] = '\0';

    fclose(f);
    f = NULL;

    _celp_return = str;

    _celp_clean(str_file) {
        if (f != NULL) fclose(f);
        if (str.count > 0) _celp_da_free(&str, _celp_err);
    }

    _celp_expr_returnf(str_file);
}

CELP_DEF celp_strv_t 
celp_strv_cstr_n(celp_ccharp c, celp_usize n)
{
    return (celp_strv_t) {
        .items = c,
        .count = n,
    };
}

CELP_DEF celp_strv_t 
celp_strv_cstr(celp_ccharp c)
{
    return celp_strv_cstr_n(c, strlen(c));
}

CELP_DEF celp_strv_t 
celp_strv_n(const celp_str_t *str, celp_usize n)
{
    return celp_strv_cstr_n(str->items, n);
}

CELP_DEF celp_strv_t 
celp_strv(const celp_str_t *str)
{
    return celp_strv_n(str, str->count);
}

CELP_DEF celp_strv_t 
celp_strv_slice(const celp_str_t *str, celp_usize start, celp_usize n)
{
    return celp_strv_cstr_n(str->items + start, n);
}

CELP_DEF void 
celp_strv_print(const celp_strv_t view)
{
    printf("%.*s\n", (int)view.count, view.items);
}

#endif //CELP_IMPLEMENTATION

//shamelessly ripped from mr tsoding
//if you dont want to keep writing celp :|
#ifdef CELP_STRIP_PREFIX
    //TYPES
    #define TRUE                    CELP_TRUE
    #define FALSE                   CELP_FALSE
    #define f32                     celp_f32
    #define f64                     celp_f64 
    #define u8                      celp_u8 
    #define u16                     celp_u16 
    #define u32                     celp_u32
    #define u64                     celp_u64
    #define i8                      celp_i8
    #define i16                     celp_i16 
    #define i32                     celp_i32 
    #define i64                     celp_i64
    #define usize                   celp_usize 
    #define isize                   celp_isize
    #define charp                   celp_charp
    #define b8                      celp_bool
    #define b32                     celp_b32
    //MISC
    #define COMP                    CELP_COMP 
    #define SWAP                    CELP_SWAP
    #define CAT                     CELP_CAT
    #define HASH                    CELP_HASH  
    #define MIN                     CELP_MIN
    #define MAX                     CELP_MAX
    #define CLAMP_MIN               CELP_CLAMP_MIN
    #define CLAMP_MAX               CELP_CLAMP_MAX
    #define CLAMP                   CELP_CLAMP
    //ERRORS
    #define err_to_str              celp_err_to_str
    //celp_log
    #define log                     celp_log
    #define LOG_INFO                CELP_LOG_INFO
    #define LOG_DEBUG               CELP_LOG_DEBUG
    #define LOG_ERROR               CELP_LOG_ERROR 
    #define LOG_TRACE               CELP_LOG_TRACE  
    #define INFO                    CELP_INFO 
    #define DEBUG                   CELP_DEBUG 
    #define ERROR                   CELP_ERROR 
    #define TRACE                   CELP_TRACE
    #define BREAK                   CELP_BREAK
    //CELP_DA
    #define da                      celp_da
    #define da_t                    celp_da_t
    #define da_init                 celp_da_init
    #define da_clear                celp_da_clear
    #define da_is_empty             celp_da_is_empty
    #define da_reserve              celp_da_reserve
    #define da_resize               celp_da_resize
    #define da_append               celp_da_append
    #define da_append_n             celp_da_append_n
    #define da_last                 celp_da_last
    #define da_pop                  celp_da_pop
    #define da_remove               celp_da_remove
    #define da_foreach              celp_da_foreach
    #define da_free                 celp_da_free
    #define da_info                 celp_da_info
    //celp_ll
    #define ll                      celp_ll 
    #define ll_t                    celp_ll_t
    #define ll_init                 celp_ll_init
    #define ll_is_empty             celp_ll_is_empty
    #define ll_get_first            celp_ll_get_first
    #define ll_get_last             celp_ll_get_last
    #define ll_add                  celp_ll_add
    #define ll_add_first            celp_ll_add_first
    #define ll_add_last             celp_ll_add_last
    #define ll_add                  celp_ll_add
    #define ll_remove_first         celp_ll_remove_first
    #define ll_remove_last          celp_ll_remove_last
    #define ll_remove_at_index      celp_ll_remove_at_index
    #define ll_remove_node          celp_ll_remove_node
    #define ll_print_int            celp_ll_print_int
    #define ll_foreach              celp_ll_foreach
    #define ll_free                 celp_ll_free
    #define ll_info                 celp_ll_info
    //celp_links
    #define link_t                  celp_link_t
    #define link_part_of            celp_link_part_of
    #define links_t                 celp_links_t
    #define links_init              celp_links_init
    #define links_add               celp_links_add
    #define links_unlink            celp_links_unlink
    #define lniks_foreach           celp_links_foreach
    //celp_map
    #define kv                      celp_kv
    #define kv_t                    celp_kv_t
    #define map                     celp_map
    #define map_t                   celp_map_t 
    #define map_init                celp_map_init
    #define map_is_empty            celp_map_is_empty
    #define map_insert              celp_map_insert
    #define map_increment           celp_map_increment
    #define map_get                 celp_map_get
    #define map_contains            celp_map_contains
    #define map_remove              celp_map_remove
    #define map_free                celp_map_free
    #define map_info                celp_map_info
    //celp_str
    #define str_t                   celp_str_t
    #define str_eq                  celp_str_eq 
    #define str                     celp_str 
    #define str_append_n            celp_str_append_n
    #define str_append              celp_str_append
    #define str_free                celp_str_free 
    //celp_strv
    #define strv_t                  celp_strv_t 
    #define strv_eq                 celp_strv_eq
    #define strv_cstr_n             celp_strv_cstr_n
    #define strv_cstr               celp_strv_cstr
    #define strv_n                  celp_strv_n 
    #define strv                    celp_strv 
    #define strv_slice              celp_strv_slice
    #define strv_print              celp_strv_print

#ifdef CELP_TEST
    #define EXPECT                  CELP_EXPECT
    #define EXPECT_EQ               CELP_EXPECT_EQ
    #define EXPECT_NEQ              CELP_EXPECT_NEQ
    #define EXPECTF                 CELP_EXPECTF
    #define EXPECTF_EQ              CELP_EXPECTF_EQ
    #define EXPECTF_NEQ             CELP_EXPECTF_NEQ
    #define TESTCASE                CELP_TESTCASE 
    #define TEST_SETUP              CELP_TEST_SETUP 
    #define TEST_TEARDOWN           CELP_TEST_TEARDOWN
    #define TEST_SUITE_START        CELP_TEST_SUITE_START
    #define TEST_SUITE_ADD_TEARDOWN CELP_TEST_SUITE_ADD_TEARDOWN
    #define TEST_SUITE_ADD_SETUP    CELP_TEST_SUITE_ADD_SETUP
    #define TEST_SUITE_ADD_TEST     CELP_TEST_SUITE_ADD_TEST
    #define TEST_SUITE_END          CELP_TEST_SUITE_END
    #define TEST_SUITE_RUN          CELP_TEST_SUITE_RUN
    #define TEST_SUITE_REPORT       CELP_TEST_SUITE_REPORT
    #define TEST_SUITE_DESTROY      CELP_TEST_SUITE_DESTROY
#endif //CELP_TEST
       

#ifdef CELP_PROFILE
    #define PROFILE_TIME_S          CELP_PROFILE_TIME_S
    #define PROFILE_TIME_MS         CELP_PROFILE_TIME_MS
    #define PROFILE_TIME_NS         CELP_PROFILE_TIME_NS
    #define PROFILE_CREATE          CELP_PROFILE_CREATE
    #define PROFILE_PARENT_SET      CELP_PROFILE_PARENT_SET
    #define PROFILE_GET             CELP_PROFILE_GET
    #define PROFILE_PARENT          CELP_PROFILE_PARENT
    #define PROFILE_START           CELP_PROFILE_START
    #define PROFILE_ELAPSED         CELP_PROFILE_ELAPSED
    #define PROFILE_COUNT_ADD       CELP_PROFILE_COUNT_ADD
    #define PROFILE_COUNT_SET       CELP_PROFILE_COUNT_SET
    #define PROFILE_COUNT_GET       CELP_PROFILE_COUNT_GET
    #define PROFILE_TIME_SET        CELP_PROFILE_TIME_SET
    #define PROFILE_TIME_GET        CELP_PROFILE_TIME_GET
    #define PROFILE_SET             CELP_PROFILE_SET
    #define PROFILE_END             CELP_PROFILE_END
    #define PROFILE_REPORT          CELP_PROFILE_REPORT
    #define PROFILE_FREE            CELP_PROFILE_FREE
#endif //CELP_PROFILE

#ifdef CELP_MATH 
    //v2
    #define v2                      celp_v2
    #define v2_t                    celp_v2_t
    #define v2_add                  celp_v2_add
    #define v2_sub                  celp_v2_sub
    #define v2_dot                  celp_v2_dot
    #define v2_cross                celp_v2_cross
    #define v2_scale                celp_v2_scale
    //v3
    #define v3                      celp_v3
    #define v3_t                    celp_v3_t
    #define v3_add                  celp_v3_add
    #define v3_sub                  celp_v3_sub
    #define v3_mul                  celp_v3_mul
    #define v3_div                  celp_v3_div
    #define v3_dot                  celp_v3_dot
    #define v3_scale                celp_v3_scale
    #define v3_cross                celp_v3_cross
    #define v3_len                  celp_v3_len
    #define v3_norm                 celp_v3_norm
    #define v3_dist_sq              celp_v3_dist_sq
    #define v3_dist                 celp_v3_dist
    #define v3_neg                  celp_v3_neg
    #define v3_contains_neg         celp_v3_contains_neg
    #define v3_contains_zero        celp_v3_contains_zero
    #define v3_is_empty             celp_v3_is_empty
    #define v3_min                  celp_v3_min
    #define v3_max                  celp_v3_max
    #define v3f_str                 celp_v3f_str
    //v4
    #define v4                      celp_v4
    #define v4_t                    celp_v4_t
    #define v4f_str                 celp_v4f_str
    #define v3_to_v4                celp_v3_to_v4 
    #define v4_norm                 celp_v4_norm
    #define v4_to_v3                celp_v4_to_v3
    #define v4_dot                  celp_v4_dot
    //m4
    #define m4                      celp_m4
    #define m4_t                    celp_m4_t 
    #define m4_id                   celp_m4_id
    #define m4_trans                celp_m4_trans
    #define m4_scale                celp_m4_scale
    #define m4_scalev               celp_m4_scalev
    #define m4_rotx                 CELP_m4_rotx
    #define m4_roty                 CELP_m4_roty
    #define m4_rotz                 CELP_m4_rotz 
    #define m4_v4_mul               celp_m4_v4_mul
    #define m4_mul                  celp_m4_mul
    //m4 wrappers 
    #define v4_trans                celp_v4_trans
    #define v3_trans                celp_v3_trans
    #define v4_scale                celp_v4_scale 
    #define v4_scalev               celp_v4_scalev

#endif //CELP_MATH
       
#ifdef CELP_DONT_CLASH_WITH_RAYLIB

#undef log
#undef LOG_DEBUG
#undef LOG_TRACE
#undef LOG_ERROR
#undef LOG_INFO

#endif // CELP_DONT_CLASH_WITH_RAYLIB

#endif //CELP_STRIP_PREFIX
       
#endif //_CELP_H
