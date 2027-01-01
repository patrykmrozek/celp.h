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
 *  celp__last_err instead.
 */

#ifndef _CELP_H
#define _CELP_H

#if !defined(__GNUC__)
#    error "celp.h needs GNU C compatible compiler"
#endif

#define CELP_PRIVATE static
#define CELP_INLINE  inline
#define CELP_PRIVIN CELP_PRIVATE CELP_INLINE

#ifndef CELP_DEF
#define CELP_DEF
#endif //CELP_DEF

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
#include <stdbool.h>
#include <stdint.h>
#include <time.h>

#if defined(__STDC_VERSION__) && __STDC_VERSION__ > 201710L
#    define CELP_TYPEOF typeof
#else
#    define CELP_TYPEOF __typeof__
#endif 

#define CELP_TRUE   1
#define CELP_FALSE  0

typedef float       celp_f32;
typedef double      celp_f64;
typedef uint8_t     celp_u8;
typedef uint16_t    celp_u16;
typedef uint32_t    celp_u32;
typedef uint64_t    celp_u64;
typedef int8_t      celp_i8;
typedef int16_t     celp_i16;
typedef int32_t     celp_i32;
typedef int64_t     celp_i64;
typedef size_t      celp_usize;
typedef ssize_t     celp_isize;
typedef char*       celp_charp;
typedef const char* celp_ccharp;
#define celp_b8     celp_u8
#define celp_b32    celp_u32
#define celp_bool   celp_b8

#define CELP_EXTENSION        __extension__
#define CELP_MAYBE_UNUSED     __attribute__((unused))
#define CELP_UNUSED(x)        ((void)(x))
#define CELP_UNREACHABLE(msg) CELP_WARN(msg); abort();

#define CELP__STMT_START do {
#define CELP__STMT_END   } while(0)

#define CELP__EXPR_START CELP_EXTENSION ({
#define CELP__EXPR_END   })

/*util*/
#define CELP_COMPARE(a, b) \
    memcmp(&(a), &(b), sizeof(a))

#define CELP_SWAP(a, b) \
    CELP__STMT_START \
        CELP_TYPEOF((a)) _tmp = (a); \
        (a) = (b); \
        (b) = _tmp; \
    CELP__STMT_END

#define CELP_MAX(a, b) (((a) > (b)) ? (a) : (b))
#define CELP_MIN(a, b) (((a) < (b)) ? (a) : (b))

#define CELP_CLAMP_MIN(x, min) \
    ((x) < (min) ? (min) : (x))

#define CELP_CLAMP_MAX(x, max) \
    ((x) > (max) ? (max) : (x))

#define CELP_CLAMP(x, min, max) \
    ((x) < (min) ? (min) : (x) > (max) ? (max) : (x))

#define CELP__STRINGIFY(x) #x
#define CELP_STRINGIFY(x)  CELP__STRINGIFY(x)
#define CELP_STRINGIFY_CASE(x) \
    case (x): return CELP_STRINGIFY(x)

#define CELP__CAT(a, b) a##b
#define CELP_CAT(a, b) CELP__CAT(a, b)

#define CELP__CATTT(a, b, c) a##b##c
#define CELP_CATTT(a, b, c) CELP__CATTT(a, b, c)

#define CELP_JOIN_WITH_UNDERSCORE(x, y) CELP_CATTT(x, _, y)
#define CELP_PREFIX CELP_JOIN_WITH_UNDERSCORE
#define CELP_SUFFIX CELP_JOIN_WITH_UNDERSCORE

#define CELP_STRUCT(prefix) CELP_SUFFIX(prefix, s)
#define CELP_TYPE(prefix)   CELP_SUFFIX(prefix, t)
#define CELP_ENUM(prefix)   CELP_SUFFIX(prefix, e)

#define CELP_COUNT_OF(arrp) (sizeof(arrp) / sizeof(*arrp)) 

/*genrates an enum with to_str functionality
 * name is used to generate the enum (_e), type (_t) and the to_str function
 * (_to_str)
 * vals must be a declaration of the enum contents in X macro format, eg:
 *      #define VALS(X) X(VAL1) X(VAL2)...
 * the to_str func handles invalid cases, though sometimes not all members of
 * an enum would want to have a to_str, this hasn't been handled yet..
 * (for eg: SOME_ENUM_COUNT)
*/
#define CELP__X_ENUM(x) x,
#define CELP__X_STR(x) [x] = CELP_STRINGIFY(x),

#define CELP_MAKE_ENUM(name, vals) \
    typedef enum CELP_ENUM(name) { \
        vals(CELP__X_ENUM) \
    } CELP_TYPE(name); \
    \
    CELP_PRIVATE CELP_INLINE celp_ccharp \
    CELP_SUFFIX(name, to_str)(CELP_TYPE(name) celp__enum_member)\
    { \
        CELP_PRIVATE celp_ccharp celp__enum_strs[] = {vals(CELP__X_STR)}; \
        if ((celp_usize)celp__enum_member >= CELP_COUNT_OF(celp__enum_strs) || \
            !celp__enum_strs[celp__enum_member]) {\
            return "[UNKNOWN ENUM MEMBER FOR " CELP_STRINGIFY(name) "]"; \
        }\
        return celp__enum_strs[celp__enum_member]; \
    }

#define CELP_FFL      __FILE__, __FUNCTION__, __LINE__
#define CELP_FFL_NULL   NULL,       NULL,         0

//djb2 hash alg
#define CELP_HASH(buffer, buffer_size) \
    CELP__EXPR_START \
        celp_u32 _hash = 5381; \
        for (celp_usize _i = 0; _i < (buffer_size); _i++) { \
            _hash = ((_hash << 5) + _hash) + (celp_u32)(buffer)[_i]; \
        } \
        _hash; \
    CELP__EXPR_END

// celp time
#define celp_time_t celp_u64

#define CELP_TIME_TO_S(t)  ((celp_f64)(t) / 1000000000.0) 
#define CELP_TIME_TO_MS(t) ((celp_f64)(t) / 1000000.0) 
#define CELP_TIME_TO_US(t) ((celp_f64)(t) / 1000.0) 

CELP_PRIVIN celp_time_t
celp_time_now(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);

    //returns nanosec
    return (celp_time_t)ts.tv_sec * 1000000000ULL + 
           (celp_time_t)ts.tv_nsec;
}

//celp color
typedef struct celp_color_s {
    celp_u8 r, g, b;
} celp_color_t;

#define CELP_COLOR(r, g, b) ((celp_color_t){(r),(g),(b)})

#define CELP_COLOR_GREEN CELP_COLOR(0, 255, 0)
#define CELP_COLOR_RED   CELP_COLOR(255, 0, 0)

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
 *celp_log(celp_u8 priority,      - log priority, lower=more important
           celp_log_kind_t log,   - log kind
           celp_ccharp file,      - __FILE__
           celp_ccharp func,      - __FUNCTION__
           celp_u32 line,         - __LINE__
           FILE *out,             - which output to write to (e.g stdout,..)
           celp_color_t col       - rgb color value of the tag
           celp_ccharp tag,       - log tag (e.g "[ERROR] ") - gets prepended
           const char* fmt_string,- format string ("x: %f, y: %f")
           ...);                  - variadic arguments to fill the fmt_string
 *
 * celp_log_buf() is the same, but takes a buffer and its size, writes the
 * message there instead.
 *
 * That being said, There exist many user friendly macro 
 * wrappers for general use.
 *
 * celp_log_kind_t is a private enumeration. It is defined this way so that
 * a user can call the wrapper enums defined below which automatically override
 * unecessary parameters based on the log type (except for CELP_LOG_KIND_NONE).
 * For example, with INFO and DEBUG logs, we don't care to log any tracing 
 * information, so it is overridden with NULL'd out values. On the other hand,
 * ERROR and TRACE do need tracing information, so we automatically fill this 
 * out when this "enum" is passed in. These can be called as follows:
 *
 *     celp_log(0, CELP_LOG_INFO_ARGS, "[MY TAG] ", "what is this: %f", x);
 *     celp_log(0, CELP_LOG_ERROR_ARGS, "[FAIL] ", "what is that: %d", y);
 *
 * Then, theres our highest level of abstraction macros, which fill out every 
 * field for the user, bar the fmt string and args, and priority where needed.
 * These can be called as follows:
 *  
 *     CELP_INFO("Something!");
 *     CELP_DEBUG(0, "This is an important debug!");
 *     CELP_ERROR("X incorrect value! %f", x);
 *
 * And finally an example using the function wihtout any wrappers:
 *
 *     celp_charp name = "John";
 *     celp_u32 buffer_len = 256;
 *     char buffer[buffer_len];
 *     celp_log_buf(0, CELP_LOG_KIND_NONE, CELP_FFL, NULL,
 *                   buffer, buffer_len, 0,255,0, "[MY INFO] ", 
 *              "Hello my name is %s", name);
 */

typedef enum celp_log_kind_e {
   CELP_LOG_KIND_NONE, /* if user wants explicit functionality */
   CELP_LOG_KIND_INFO,
   CELP_LOG_KIND_DEBUG,
   CELP_LOG_KIND_ERROR,
   CELP_LOG_KIND_TRACE,
   CELP_LOG_KIND_WARN,
} celp_log_kind_t;

#define CELP_LOG_COLOR_RESET    "\033[0m"
#define CELP_LOG_COLOR_FMT      "\033[38;2;%d;%d;%dm"
#define CELP_LOG_COLOR_ARG(c)   (c).r, (c).g, (c).b      
#define CELP_LOG_COLOR_MAX_LEN  20

#define CELP__LOG_COLOR(r, g, b) "\033[38;2;" \
                                CELP_STRINGIFY(r)";" \
                                CELP_STRINGIFY(g)";" \
                                CELP_STRINGIFY(b)"m" 
#define CELP_LOG_COLOR(c) \
    CELP__LOG_COLOR(CELP_LOG_COLOR_ARG((c)))

#define CELP_LOG_COLOR_INFO  CELP_COLOR(188, 188, 188)
#define CELP_LOG_COLOR_DEBUG CELP_COLOR(200, 50,  255)
#define CELP_LOG_COLOR_ERROR CELP_COLOR_RED
#define CELP_LOG_COLOR_TRACE CELP_COLOR(255, 220, 0)
#define CELP_LOG_COLOR_WARN  CELP_COLOR(255, 100, 0)

#define CELP_LOG_INFO_ARGS  \
    CELP_LOG_KIND_INFO,  \
    CELP_FFL_NULL, \
    stdout, \
    CELP_LOG_COLOR_INFO 

#define CELP_LOG_DEBUG_ARGS \
    CELP_LOG_KIND_DEBUG, \
    CELP_FFL_NULL, \
    stdout, \
    CELP_LOG_COLOR_DEBUG

#define CELP_LOG_ERROR_ARGS \
    CELP_LOG_KIND_ERROR, \
    CELP_FFL, \
    stderr, \
    CELP_LOG_COLOR_ERROR

#define CELP_LOG_TRACE_ARGS \
    CELP_LOG_KIND_TRACE, \
    CELP_FFL, \
    stdout, \
    CELP_LOG_COLOR_TRACE

#define CELP_LOG_WARN_ARGS \
    CELP_LOG_KIND_WARN, \
    CELP_FFL_NULL, \
    stderr, \
    CELP_LOG_COLOR_WARN

#if defined(CELP_LOG_MODE_ALL) ||   \
    defined(CELP_LOG_MODE_INFO) ||  \
    defined(CELP_LOG_MODE_DEBUG) || \
    defined(CELP_LOG_MODE_ERROR) || \
    defined(CELP_LOG_MODE_TRACE) || \
    defined(CELP_LOG_MODE_WARN) 
    
    #define CELP_LOG_MODE_ENABLED

#endif // LOG_MODE_ENABLED

#ifdef CELP_LOG_MODE_ENABLED

    #define CELP_INFO(fmt, ...) \
        celp_log(0,   CELP_LOG_INFO_ARGS,  "[INFO] ", fmt, ##__VA_ARGS__)

    #define CELP_DEBUG(pri, fmt, ...) \
        celp_log(pri, CELP_LOG_DEBUG_ARGS, "[DEBUG] ", fmt, ##__VA_ARGS__)

    #define CELP_ERROR(fmt, ...) \
        celp_log(0,   CELP_LOG_ERROR_ARGS, "[ERROR] ", fmt, ##__VA_ARGS__)

    #define CELP_TRACE(pri, fmt, ...) \
        celp_log(pri, CELP_LOG_TRACE_ARGS, "[TRACE] ", fmt, ##__VA_ARGS__)

    #define CELP_WARN(fmt, ...) \
        celp_log(0,   CELP_LOG_WARN_ARGS,  "[WARN] ", fmt, ##__VA_ARGS__)

    #define CELP_BREAK(pri) \
        celp_log(pri, CELP_LOG_DEBUG_ARGS, "", "")

#else
                       
#define CELP_INFO(...)  ((void)0)
#define CELP_DEBUG(...) ((void)0)
#define CELP_ERROR(...) ((void)0)
#define CELP_TRACE(...) ((void)0)
#define CELP_WARN(...)  ((void)0)
#define CELP_BREAK(...) ((void)0)
                               
#endif //CELP_MODE_ENABLED
       
#define celp_log(...)      celp__log_out(__VA_ARGS__)
#define celp_log_buf(...) celp__log_buf(__VA_ARGS__)

#define celp__log_out(_pri, _kind, \
                      _fi, _fu, _li, \
                      _out, _col, _tag, \
                      _fmt, ...) \
                      \
    celp__log((_pri), (_kind), \
              (_fi), (_fu), (_li), \
              (_out), NULL, 0, \
              (_col), (_tag), (_fmt), ##__VA_ARGS__)

#define celp__log_buf(_pri, _kind, \
                       _fi, _fu, _li, \
                       _out, _buff, _buff_size, \
                       _col, _tag, \
                       _fmt, ...) \
                       \
    celp__log((_pri), (_kind), \
              (_fi), (_fu), (_li), \
              NULL, (_buff), (_buff_size), \
              (_col) (_tag), (_fmt), ##__VA_ARGS__)

CELP_DEF void 
celp__log(celp_u8 priority,
         celp_log_kind_t kind,
         celp_ccharp file,
         celp_ccharp func,
         celp_u32 line,
         FILE *out, 
         celp_charp buff,
         celp_u32 buff_size,
         celp_color_t col,
         celp_ccharp tag,
         const char* fmt_string,
         ...);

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
 * celp__last_err, which records the last error that occured, along with where.
 * This can be accessed by the helper functions celp_last_err*() to get the err
 * or print etc..
 */

#define CELP_ERR_VALS(X) \
    X(CELP_ERR_OK) \
    X(CELP_ERR_TYPE) \
    X(CELP_ERR_OOB) \
    X(CELP_ERR_ALLOC) \
    X(CELP_ERR_EMPTY) \
    X(CELP_ERR_ARG) \
    X(CELP_ERR_MISSING) \
    X(CELP_ERR_INVALID) \
    X(CELP_ERR_FOPEN) \
    X(CELP_ERR_FSEEK) \
    X(CELP_ERR_FTELL) \
    X(CELP_ERR_FREAD) \
    X(CELP_ERR_UNKNOWN)

CELP_MAKE_ENUM(celp_err, CELP_ERR_VALS)

#define CELP_OK(e)  ((e) == CELP_ERR_OK)
#define CELP_NOK(e) ((e) != CELP_ERR_OK)

typedef struct celp_err_info_s {
    celp_err_t err_code;
    celp_ccharp file;
    celp_ccharp func;
    celp_usize line;
} celp_err_info_t;

extern celp_err_info_t celp__last_err;

CELP_PRIVIN void 
celp_last_err_clear(void)
{
    celp__last_err.err_code = CELP_ERR_OK;
    celp__last_err.file = "";
    celp__last_err.func = "";
    celp__last_err.line = 0;
}

CELP_PRIVIN celp_err_info_t 
celp_last_err_info(void)
{
    return celp__last_err;
}

CELP_PRIVIN celp_err_t 
celp_last_err(void)
{
    return celp__last_err.err_code;
}

#define celp__err_opt(err, ...) (err)
#define CELP_ERR_OPT(...) celp__err_opt(__VA_OPT__(__VA_ARGS__,) NULL)

#define CELP_ERR_CLEAR(err)         (*(err) = CELP_ERR_OK)
#define CELP_ERR_SET(err, err_code) (*(err) = (err_code))
#define CELP_ERR_FAILED(err)        CELP_NOK((*err))

#define CELP_ERR_SET_LAST(_code, _file, _func, _line) \
    CELP__STMT_START \
        celp__last_err.err_code = (_code); \
        celp__last_err.file = (_file); \
        celp__last_err.func = (_func); \
        celp__last_err.line = (_line); \
    CELP__STMT_END

#define CELP_ERR_INIT(err) \
    celp_err_t *celp__err_in = (err); \
    celp_err_t celp__err_local = CELP_ERR_OK; \
    celp_err_t *celp__err = (celp__err_in) ? celp__err_in : \
                                            &celp__err_local; \
    CELP_ERR_CLEAR(celp__err); \

#ifdef CELP_PANIC_ON_ERR
#   define CELP_PANIC(fmt, ...) \
        celp_log(0, CELP_LOG_ERROR_ARGS, "[PANIC]", fmt, ##__VA_ARGS__); \
        abort();
#else
#   define CELP_PANIC(fmt, ...) (void)(fmt)
#endif

#define CELP_ERR_RAISE(err, err_code) \
    CELP__STMT_START \
        CELP_ERR_SET((err), (err_code)); \
        celp_ccharp _fname = \
            (celp__fname) ? (celp__fname) : __FILE__; \
        CELP_ERR_SET_LAST((err_code), __FILE__, _fname, __LINE__); \
        CELP_PANIC("%s", celp_err_to_str(err_code)); \
    CELP__STMT_END

/* celp internal helper api */
/*
 * These helpers are to aid the implementation and design of the macros and
 * functions.
 *
 * Some internal state is created upon calling _INIT, such as an internal out
 * label, an fname which is used for error reporting, and an optional return 
 * type.
 *
 * *_CLEAN helpers deal with macros that require cleanup after an error occurs
 * (for example any init macro that allocs, but later some error occurs)
 *
 * Expressions initialize a return value under the hood "celp__return_val", and
 * "returns" said value when CELP__RETURN is called. If celp__return_val is
 * set at some point during a macro/function, then CELP__RETURN() need not be 
 * passed any arguments, but to avoid having to set VAL and then call RETURN,
 * you can directly pass in the return value to CELP__RETURN, which internally
 * populates VAL. This is done to enforce declaring this return value before
 * any error handling is done.
 *
 * CELP__END exixts only so that all of our error handling helpers like 
 * _REQUIRE or _PROPOGATE etc.. don't break, since they all refer to
 * the out label.
 */

#define CELP_OUT       celp__out
#define CELP_OUT_CLEAN celp__out_clean

#define CELP__INIT(err, fname, ...) \
     __label__ CELP_OUT; \
     CELP_MAYBE_UNUSED celp_ccharp celp__fname = CELP_STRINGIFY(fname); \
     CELP_ERR_INIT((err)); \
     __VA_OPT__(__VA_ARGS__ celp__return_val = {0};)

#define CELP__INIT_CLEAN(err, fname, ...) \
     __label__ CELP_OUT_CLEAN; \
     CELP__INIT((err), fname __VA_OPT__(, __VA_ARGS__))

#define CELP__FAIL(err_code) \
    CELP__STMT_START \
        CELP_ERR_RAISE(celp__err, (err_code)); \
        goto CELP_OUT; \
    CELP__STMT_END

#define CELP__REQUIRE(cond, err_code) \
    CELP__STMT_START \
        if (!(cond)) { \
            CELP__FAIL((err_code)); \
        } \
    CELP__STMT_END

#define CELP__FAIL_CLEAN(err_code) \
    CELP__STMT_START \
        CELP_ERR_RAISE(celp__err, (err_code)); \
        goto CELP_OUT_CLEAN; \
    CELP__STMT_END

#define CELP__REQUIRE_CLEAN(cond, err_code) \
    CELP__STMT_START \
        if (!(cond)) { \
            CELP__FAIL_CLEAN((err_code)); \
        } \
    CELP__STMT_END

#define CELP__PROPOGATE() \
    CELP__STMT_START \
        if (CELP_ERR_FAILED(celp__err)) { \
            goto CELP_OUT; \
        } \
    CELP__STMT_END

#define CELP__PROPOGATE_CLEAN() \
    CELP__STMT_START \
        if (CELP_ERR_FAILED(celp__err)) { \
            goto CELP_OUT_CLEAN; \
        } \
    CELP__STMT_END

#define CELP__CLEAN \
    goto CELP_OUT; \
    CELP_OUT_CLEAN:

#define CELP__RETURN(...) \
    __VA_OPT__(celp__return_val = __VA_ARGS__); \
    CELP_OUT: \
        celp__return_val;

#define CELP__FUNC_RETURN(...) \
    __VA_OPT__(celp__return_val = __VA_ARGS__); \
    CELP_OUT: \
        return celp__return_val;

#define CELP__END() \
    CELP_OUT: \
        ((void)0) \

#undef CELP_OUT
#undef CELP_OUT_CLEAN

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
 *
 *  or if you want to handle errors:
 *      celp_err_t err;
 *      celp_example(TYPE);
 *      celp_example_t(TYPE) object;
 *      celp_example_init(&object, &err);
 *      if (!CELP_OK(err)) do something..
 *
 *      celp_example_operation(&object, &err);
 *      if (!CELP_OK(err)) do something
 *
 *      celp_example_free(&object);
 */

/* celp stack */
/*
 * celp_stack(int);
 * celp_stack_t(int) s;
 * celp_stack_init(&s);
 * celp_stack_push(&s, 10);
 * int popped = celp_stack_pop(&s);
 */
#define celp_stack_fmt "stack<%p> sp: %u, max: %zu"
#define celp_stack_arg(s) (s)->data, (s)->sp, (s)->max
#define celp_stack_print(s) \
    celp_log(0, CELP_LOG_INFO_ARGS, "[STACK] ", \
             celp_stack_fmt, celp_stack_arg((s)))

#define celp__stack(T)  CELP_SUFFIX(celp_stack, T)
#define celp_stack_s(T) CELP_STRUCT(celp__stack(T))
#define celp_stack_t(T) CELP_TYPE(celp__stack(T))

#define celp_stack(T, count) \
    typedef struct celp_stack_s(T) { \
        T data[(count)]; \
        celp_u32 sp; \
        celp_usize max; \
    } celp_stack_t(T);

#define celp__stack_init(s) \
    CELP__STMT_START \
        /*(s)->data = {0};*/ \
        (s)->sp = 0; \
        (s)->max = CELP_COUNT_OF((s)->data); \
    CELP__STMT_END

#define celp__stack_push(s, x, err) \
    CELP__STMT_START \
        CELP__INIT((err), stack_push); \
        CELP__REQUIRE((s)->sp+1 < (s)->max, CELP_ERR_OOB); \
        (s)->data[(s)->sp++] = (x); \
        CELP__END(); \
    CELP__STMT_END

#define celp__stack_pop(s, err) \
    CELP__EXPR_START \
        CELP__INIT((err), stack_pop, typeof((s)->data[0])); \
        CELP__REQUIRE((s)->sp > 0, CELP_ERR_OOB); \
        CELP__RETURN((s)->data[--(s)->sp]); \
    CELP__EXPR_END

#define celp_stack_init(s) \
    celp__stack_init((s))

#define celp_stack_push(s, x, ...) \
    celp__stack_push( \
            (s), (x), \
            CELP_ERR_OPT(__VA_ARGS__))

#define celp_stack_pop(s, ...) \
    celp__stack_pop( \
            (s), \
            CELP_ERR_OPT(__VA_ARGS__))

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
#define celp_da_fmt     "dynamic array<%p> count: %zu, capacity: %zu"
#define celp_da_arg(da) (da)->items, (da)->count, (da)->capacity
#define celp_da_print(da) \
    celp_log(0, CELP_LOG_INFO_ARGS, "[DA] ", \
             celp_da_fmt, celp_da_arg((da)))

#define celp__da(T)  CELP_SUFFIX(celp_da, T)
#define celp_da_s(T) CELP_STRUCT(celp__da(T))
#define celp_da_t(T) CELP_TYPE(celp__da(T))

#define celp_da(T) \
    typedef struct celp_da_s(T) { \
        T* items; \
        celp_usize count; \
        celp_usize capacity; \
    } celp_da_t(T);

#define CELP_DA_INITIAL_CAPACITY 256

#define _da_items_t(da) CELP_TYPEOF((da)->items)
#define _da_item_t(da)  CELP_TYPEOF(*(da)->items)

#define celp__da_clear(da) \
    CELP__STMT_START \
        (da)->items = NULL;\
        (da)->count = 0;\
        (da)->capacity = 0;\
    CELP__STMT_END

#define celp__da_reserve(da, expected_capacity, err) \
    CELP__STMT_START\
        CELP__INIT((err), da_reserve); \
        \
        if ((expected_capacity) > (da)->capacity) {\
            celp_usize _new_capacity = (da)->capacity; \
            \
            if (_new_capacity == 0) {\
                _new_capacity = CELP_DA_INITIAL_CAPACITY;\
            }\
            while (_new_capacity < (expected_capacity)) {\
                _new_capacity *= 2;\
            }\
            _da_items_t((da)) _new_items = \
                CELP_REALLOC((da)->items, _new_capacity * sizeof((da)->items[0]));\
            \
            CELP__REQUIRE(_new_items != NULL, CELP_ERR_ALLOC); \
            \
            (da)->items = _new_items; \
            (da)->capacity = _new_capacity; \
        }\
        CELP__END(); \
    CELP__STMT_END

#define celp__da_resize(da, size, err) \
    CELP__STMT_START \
        CELP__INIT((err), da_resize); \
        \
        celp__da_reserve((da), (size), celp__err); \
        CELP__PROPOGATE(); \
        (da)->count = (size); \
        \
        CELP__END(); \
    CELP__STMT_END

#define celp__da_append(da, item, err) \
    CELP__STMT_START\
        CELP__INIT((err), da_append); \
        \
        celp__da_reserve((da), (da)->count + 1, celp__err);\
        CELP__PROPOGATE(); \
        \
        (da)->items[(da)->count++] = (item);\
        \
        CELP__END(); \
    CELP__STMT_END

#define celp__da_append_n(da, new_items, new_items_count, err) \
    CELP__STMT_START \
        CELP__INIT((err), da_append_many); \
        \
        celp__da_reserve((da), (da)->count + (new_items_count), celp__err); \
        CELP__PROPOGATE(); \
        \
        memcpy((da)->items + (da)->count, (new_items), \
               (new_items_count)*sizeof(*(da)->items)); \
        (da)->count += (new_items_count); \
        \
        CELP__END(); \
    CELP__STMT_END

#define celp__da_last(da, err) \
    CELP__EXPR_START \
        CELP__INIT((err), da_last, _da_item_t((da))); \
        CELP__REQUIRE((da)->count > 0, CELP_ERR_EMPTY); \
        CELP__RETURN((da)->items[(da)->count-1]); \
     CELP__EXPR_END

#define celp__da_pop(da, err) \
    CELP__EXPR_START \
        CELP__INIT((err), da_pop, _da_item_t((da))); \
        CELP__REQUIRE((da)->count > 0, CELP_ERR_EMPTY); \
        CELP__RETURN((da)->items[--(da)->count]); \
    CELP__EXPR_END

#define celp__da_remove(da, idx, err) \
    CELP__EXPR_START \
        CELP__INIT((err), da_remove, _da_item_t((da))); \
        CELP__REQUIRE((idx) < (da)->count, CELP_ERR_OOB); \
        \
        _da_item_t((da)) _temp = (da)->items[(idx)]; \
        (da)->items[(idx)] = celp__da_last((da), celp__err); \
        CELP__PROPOGATE(); \
        \
        (da)->items[(da)->count-1] = _temp; \
        \
        celp__return_val = celp__da_pop((da), celp__err); \
        CELP__PROPOGATE(); \
        \
        CELP__RETURN(); \
    CELP__EXPR_END

#define celp__da_free(da, err) \
    CELP__STMT_START \
        CELP__INIT((err), da_free); \
        CELP__REQUIRE((da) != NULL, CELP_ERR_ARG); \
        CELP_FREE((da)->items); \
        celp__da_clear(da); \
        \
        CELP__END(); \
    CELP__STMT_END

/* <<<<<<<< celp dynamic array public api >>>>>>>> */
#define celp_da_init(da) \
    celp__da_clear((da))

#define celp_da_clear(da) \
    ((da)->count = 0)

#define celp_da_is_empty(da) \
    ((da)->count == 0)

#define celp_da_reserve(da, expected_capacity, ...) \
    celp__da_reserve(\
            (da), (expected_capacity), \
            CELP_ERR_OPT(__VA_ARGS__))

#define celp_da_resize(da, size, ...) \
    celp__da_resize(\
            (da), (size), \
            CELP_ERR_OPT(__VA_ARGS__))

#define celp_da_append(da, item, ...) \
    celp__da_append(\
            (da), (item), \
            CELP_ERR_OPT(__VA_ARGS__))

#define celp_da_append_n(da, new_items, new_items_count, ...) \
    celp__da_append_n(\
            (da), (new_items), (new_items_count), \
            CELP_ERR_OPT(__VA_ARGS__))

#define celp_da_last(da, ...) \
    celp__da_last(\
            (da), \
            CELP_ERR_OPT(__VA_ARGS__))

#define celp_da_pop(da, ...) \
    celp__da_pop(\
            (da),\
            CELP_ERR_OPT(__VA_ARGS__))

#define celp_da_remove(da, idx, ...) \
    celp__da_remove(\
            (da), (idx), \
            CELP_ERR_OPT(__VA_ARGS__))

#define celp_da_foreach(da, i) \
    for (_da_item_t((da))* (i) = (da)->items; \
                           (i) < (da)->items + (da)->count; \
                           (i)++)

#define celp_da_free(da, ...) \
    celp__da_free(\
            (da),\
            CELP_ERR_OPT(__VA_ARGS__))

#define celp_da_info(da) \
    do{ \
        CELP_INFO("Dynamic Array at: %p, Capacity: %zu, Count: %zu\n", \
             (da), (da)->capacity, (da)->count); \
    CELP__STMT_END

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
 *     celp_ll(celp_u32);
 *     celp_ll_t(celp_u32) linked;
 *     celp_ll_init(&linked);
 *
 *     celp_ll_add(&linked, 5);
 *     celp_ll_add(&linked, 10);
 *
 *     celp_u32 last = celp_ll_get_last(&linked);
 *
 *     celp_ll_foreach(&linked, _node) {
 *         _node->data++;
 *     }
 *
 *     celp_lln_t(celp_u32) node = celp_ll_get_at_index_node(&linked, 1);
 */
#define celp_ll_fmt "linked list<head: %p, tail: %p> count: %zu"
#define celp_ll_arg(ll) (ll)->head, (ll)->tail, (ll)->count
#define celp_ll_print(ll) \
        celp_log(0, CELP_LOG_INFO_ARGS, "[LL] ", \
                 celp_ll_fmt, celp_ll_arg((ll)))

#define celp__lln(T)  CELP_SUFFIX(celp_lln, T)
#define celp_lln_s(T) CELP_STRUCT(celp__lln(T))
#define celp_lln_t(T) CELP_TYPE(celp__lln(T))

#define celp__ll(T)  CELP_SUFFIX(celp_ll, T)
#define celp_ll_s(T) CELP_STRUCT(celp__ll(T))
#define celp_ll_t(T) CELP_TYPE(celp__ll(T))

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

#define _lln_t(ll)      CELP_TYPEOF((ll)->head)
#define _lln_data_t(ll) CELP_TYPEOF((ll)->head->data)

#define celp__ll_create_node(ll, x, p, n, err) \
    CELP__EXPR_START \
        CELP__INIT((err), ll_create_node, _lln_t((ll))); \
        _lln_t((ll)) _node = CELP_MALLOC(sizeof(*((ll)->head))); \
        CELP__REQUIRE(_node, CELP_ERR_ALLOC); \
        _node->data = (x); \
        _node->prev = (p); \
        _node->next = (n); \
        CELP__RETURN(_node); \
    CELP__EXPR_END

#define celp__ll_reset(ll) \
    CELP__STMT_START \
        (ll)->head = NULL; \
        (ll)->tail = NULL; \
        (ll)->count = 0; \
    CELP__STMT_END

#define celp__ll_init(ll, err) \
    CELP__STMT_START \
        CELP__INIT_CLEAN((err), ll_init); \
        \
        celp__ll_reset((ll)); \
        _lln_data_t((ll)) _x_null = {0}; \
        \
        (ll)->head = celp__ll_create_node((ll), _x_null, NULL, NULL, celp__err);\
        CELP__PROPOGATE_CLEAN(); \
        \
        (ll)->tail = celp__ll_create_node((ll), _x_null, NULL, NULL, celp__err);\
        CELP__PROPOGATE_CLEAN(); \
        \
        (ll)->head->next = (ll)->tail; \
        (ll)->tail->prev = (ll)->head; \
        \
        CELP__CLEAN { \
            CELP_FREE((ll)->head); \
            CELP_FREE((ll)->tail); \
            celp__ll_reset((ll)); \
        } \
        CELP__END(); \
    CELP__STMT_END

#define celp__ll_foreach(ll, iter) \
    for (_lln_t((ll)) iter = (ll)->head->next; \
                      iter != (ll)->tail; \
                      iter = iter->next)

#define celp__ll_get_first(ll, err) \
    CELP__EXPR_START \
        CELP__INIT((err), ll_get_first, _lln_data_t((ll))); \
        CELP__REQUIRE((ll)->count > 0, CELP_ERR_EMPTY); \
        CELP__RETURN((ll)->head->next->data); \
    CELP__EXPR_END

#define celp__ll_get_first_node(ll, err) \
    CELP__EXPR_START \
        CELP__INIT((err), ll_get_first_node, _lln_t((ll))); \
        CELP__REQUIRE((ll)->count > 0, CELP_ERR_EMPTY); \
        CELP__RETURN((ll)->head->next); \
    CELP__EXPR_END

#define celp__ll_get_last(ll, err) \
    CELP__EXPR_START \
        CELP__INIT((err), ll_get_last, _lln_data_t((ll))); \
        CELP__REQUIRE((ll)->count > 0, CELP_ERR_EMPTY); \
        CELP__RETURN((ll)->tail->prev->data); \
    CELP__EXPR_END

#define celp__ll_get_last_node(ll, err) \
    CELP__EXPR_START \
        CELP__INIT((err), ll_get_last_node, _lln_t((ll))); \
        CELP__REQUIRE((ll)->count > 0, CELP_ERR_EMPTY); \
        CELP__RETURN((ll)->tail->prev); \
    CELP__EXPR_END

#define celp__ll_get_at_index_node(ll, i, err) \
    CELP__EXPR_START \
        CELP__INIT((err), ll_get_at_index_node, _lln_t((ll))); \
        CELP__REQUIRE((i) < (ll)->count, CELP_ERR_OOB); \
        \
        _lln_t((ll)) _curr = (ll)->head->next; \
        for (celp_usize _i = 0; _i < (i); _i++) \
            _curr = _curr->next; \
        \
        CELP__RETURN(_curr); \
     CELP__EXPR_END

#define celp__ll_get_at_index(ll, i, err) \
    CELP__EXPR_START \
        CELP__INIT((err), ll_get_at_index, _lln_data_t((ll))); \
        \
        _lln_t((ll)) _node = celp__ll_get_at_index_node((ll), (i), celp__err); \
        CELP__PROPOGATE(); \
        \
        CELP__RETURN(_node->data); \
     CELP__EXPR_END

#define celp__ll_add_after(ll, x, n, err) \
    CELP__STMT_START \
        CELP__INIT((err), ll_add_after); \
        CELP__REQUIRE((n) != (ll)->tail, CELP_ERR_ARG); \
        \
        _lln_t((ll)) _node = \
            celp__ll_create_node((ll), (x), (n), (n)->next, celp__err); \
        CELP__PROPOGATE(); \
        \
        _node->prev->next = _node; \
        _node->next->prev = _node; \
        (ll)->count++; \
        \
        CELP__END(); \
    CELP__STMT_END

#define celp__ll_add_first(ll, x, err) \
    CELP__STMT_START \
        CELP__INIT((err), ll_add_first); \
        \
        celp__ll_add_after((ll), (x), (ll)->head, celp__err); \
        CELP__PROPOGATE(); \
        \
        CELP__END(); \
    CELP__STMT_END

#define celp__ll_add_last(ll, x, err) \
    CELP__STMT_START \
        CELP__INIT((err), ll_add_last); \
        \
        celp__ll_add_after((ll), (x), (ll)->tail->prev, celp__err); \
        CELP__PROPOGATE(); \
        \
        CELP__END(); \
    CELP__STMT_END

#define celp__ll_remove_first(ll, err) \
    CELP__EXPR_START \
        CELP__INIT((err), ll_remove_first, _lln_data_t((ll))); \
        CELP__REQUIRE((ll)->count > 0, CELP_ERR_EMPTY); \
        \
        _lln_t((ll)) _to_remove = (ll)->head->next; \
        celp__return_val = _to_remove->data; \
        (ll)->head->next->next->prev = (ll)->head; \
        (ll)->head->next = (ll)->head->next->next; \
        CELP_FREE(_to_remove); \
        (ll)->count--; \
        \
        CELP__RETURN(); \
    CELP__EXPR_END

#define celp__ll_remove_last(ll, err) \
    CELP__EXPR_START \
        CELP__INIT((err), ll_remove_last, _lln_data_t((ll))); \
        CELP__REQUIRE((ll)->count > 0, CELP_ERR_EMPTY); \
        \
        CELP_TYPEOF((ll)->tail) _to_remove = (ll)->tail->prev; \
        celp__return_val = _to_remove->data; \
        (ll)->tail->prev->prev->next = (ll)->tail; \
        (ll)->tail->prev = (ll)->tail->prev->prev; \
        CELP_FREE(_to_remove); \
        (ll)->count--; \
        \
        CELP__RETURN(); \
    CELP__EXPR_END

#define celp__ll_remove_at_index(ll, i, err) \
    CELP__EXPR_START \
        CELP__INIT((err), ll_remove_at_index, _lln_data_t((ll))); \
        CELP__REQUIRE((i) >= 0 && (i) < (ll)->count, CELP_ERR_OOB); \
        CELP__REQUIRE((ll)->count > 0, CELP_ERR_EMPTY); \
        \
        _lln_t((ll)) _curr = celp__ll_get_at_index_node((ll), (i), celp__err);\
        CELP__PROPOGATE(); \
        \
        celp__return_val = _curr->data; \
        _curr->next->prev = _curr->prev; \
        _curr->prev->next = _curr->next; \
        CELP_FREE(_curr); \
        (ll)->count--; \
        \
        CELP__RETURN(); \
    CELP__EXPR_END

#define celp_lln_exists(n) ((n) != NULL && \
                          !((n)->next == NULL && (n)->prev == NULL))

#define celp__ll_remove_node(ll, n, err) \
    CELP__STMT_START \
        CELP__INIT((err), ll_remove_node); \
        CELP__REQUIRE((ll)->count > 0, CELP_ERR_EMPTY); \
        CELP__REQUIRE(celp_lln_exists((n)), CELP_ERR_ARG); \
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
        CELP__REQUIRE(_found, CELP_ERR_MISSING); \
        CELP__END(); \
    CELP__STMT_END

#define celp__ll_free(ll, err) \
    CELP__STMT_START \
        CELP__INIT((err), ll_free); \
        CELP__REQUIRE((ll) != NULL, CELP_ERR_ARG); \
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
        CELP__END(); \
    CELP__STMT_END

/* <<<<<<<< celp linked list public api >>>>>>>> */
#define celp_ll_init(ll, ...) \
    celp__ll_init(\
            (ll), \
            CELP_ERR_OPT(__VA_ARGS__))

#define celp_ll_is_empty(ll) \
        ((ll)->count == 0)

#define celp_ll_foreach \
        celp__ll_foreach

#define celp_ll_get_first(ll, ...) \
    celp__ll_get_first(\
            (ll), \
            CELP_ERR_OPT(__VA_ARGS__))

#define celp_ll_get_first_node(ll, ...) \
    celp__ll_get_first_node(\
            (ll), \
            CELP_ERR_OPT(__VA_ARGS__))

#define celp_ll_get_last(ll, ...) \
    celp__ll_get_last(\
            (ll), \
            CELP_ERR_OPT(__VA_ARGS__))

#define celp_ll_get_last_node(ll, ...) \
    celp__ll_get_last_node(\
            (ll), \
            CELP_ERR_OPT(__VA_ARGS__))

#define celp_ll_get_at_index(ll, i, ...) \
    celp__ll_get_at_index(\
            (ll), (i), \
            CELP_ERR_OPT(__VA_ARGS__))

#define celp_ll_get_at_index_node(ll, i, ...) \
    celp__ll_get_at_index_node(\
            (ll), (i), \
            CELP_ERR_OPT(__VA_ARGS__))

#define celp_ll_add_after(ll, x, n, ...) \
    celp__ll_add_after(\
            (ll), (x), (n), \
            CELP_ERR_OPT(__VA_ARGS__))

#define celp_ll_add_first(ll, x, ...) \
    celp__ll_add_first(\
            (ll), (x), \
            CELP_ERR_OPT(__VA_ARGS__))

#define celp_ll_add_last(ll, x, ...) \
    celp__ll_add_last(\
            (ll), (x), \
            CELP_ERR_OPT(__VA_ARGS__))

#define celp_ll_add \
        celp_ll_add_last

#define celp_ll_remove_first(ll, ...) \
    celp__ll_remove_first(\
            (ll), \
            CELP_ERR_OPT(__VA_ARGS__))

#define celp_ll_remove_last(ll, ...) \
    celp__ll_remove_last(\
            (ll), \
            CELP_ERR_OPT(__VA_ARGS__))

#define celp_ll_remove_at_index(ll, i, ...) \
    celp__ll_remove_at_index(\
            (ll), (i), \
            CELP_ERR_OPT(__VA_ARGS__))

#define celp_ll_remove_node(ll, n, ...) \
    celp__ll_remove_node(\
            (ll), (n), \
            CELP_ERR_OPT(__VA_ARGS__))

#define celp_ll_free(ll, ...) \
    celp__ll_free(\
            (ll), \
            CELP_ERR_OPT(__VA_ARGS__))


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

CELP_DEF void
celp_links_init(
        celp_links_t *links);

CELP_DEF void
celp_links_add(
        celp_links_t *links,
        celp_link_t *link);

CELP_DEF void
celp_links_unlink(
        celp_links_t *links,
        celp_link_t *link);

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
#define celp_map_fmt "map<%p> count: %zu"
#define celp_map_arg(map) (map)->buckets.items, (map)->count 
#define celp_map_print(map) \
    celp_log(0, CELP_LOG_INFO_ARGS, "[MAP] ", \
             celp_map_fmt, celp_map_arg((map)))

#define celp__map(kT, vT)  CELP_SUFFIX(CELP_SUFFIX(celp_map, kT), vT)
#define celp_map_t(kT, vT) CELP_TYPE(celp__map(kT, vT))
#define celp_map_s(kT, vT) CELP_STRUCT(celp__map(kT, vT))

#define celp__kv(kT, vT)  CELP_SUFFIX(CELP_SUFFIX(celp_kv, kT), vT) 
#define celp_kv_t(kT, vT) CELP_TYPE(celp__kv(kT, vT)) 
#define celp_kv_s(kT, vT) CELP_STRUCT(celp__kv(kT, vT)) 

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
        /*dynamic array of linked lists of kv pairs..*/ \
        celp_da_t(celp_ll_t(celp_kv_t(kT, vT))) buckets; \
        celp_usize count; \
    }  celp_map_t(kT, vT);

#define CELP_MAP_INITIAL_CAPACITY \
    CELP_DA_INITIAL_CAPACITY

#define _map_bucket_t(map)      CELP_TYPEOF(*(map)->buckets.items) //ll
#define _map_bucket_node_t(map) CELP_TYPEOF((map)->buckets.items[0].head) //lln
#define _map_kv_t(map)          CELP_TYPEOF((map)->buckets.items[_h].head->data)
#define _map_k_t(map)           CELP_TYPEOF((map)->buckets.items[0].head->data.key)
#define _map_v_t(map)           CELP_TYPEOF((map)->buckets.items[0].head->data.value)

#define celp__map_clear(map) \
    CELP__STMT_START\
        celp__da_clear(&(map)->buckets); \
        (map)->count = 0; \
    CELP__STMT_END

#define celp__map_init(map, err) \
    CELP__STMT_START \
        CELP__INIT_CLEAN((err), map_init); \
        \
        (map)->buckets.capacity = CELP_MAP_INITIAL_CAPACITY; \
        celp__da_clear(&(map)->buckets); \
        celp_usize _i = 0; \
        \
        celp__da_resize(&(map)->buckets, \
                        CELP_MAP_INITIAL_CAPACITY, \
                        celp__err); \
        CELP__PROPOGATE_CLEAN(); \
        \
        celp_da_foreach(&(map)->buckets, _b) { \
            celp__ll_init(_b, celp__err); \
            CELP__PROPOGATE_CLEAN(); \
            _i++; \
        } \
        \
        CELP__CLEAN { \
            for (celp_usize _j = 0; _j < _i; _j++) { \
                celp__ll_free(&((map)->buckets.items[_j]), NULL); \
            } \
            celp__da_free(&(map)->buckets, NULL); \
            celp__map_clear((map)); \
        } \
        CELP__END(); \
    CELP__STMT_END

#define celp__map_get_hash(map, k) \
    CELP__EXPR_START \
        const celp_u8* _k_bytes = (const celp_u8*)&(k); \
        celp_u32 _h = CELP_HASH(_k_bytes, \
                      sizeof((k))) % (map)->buckets.count; \
        _h; \
     CELP__EXPR_END

/*returns the hashed bucket, and whether or not the key was found */
#define celp__map_find_k(map, k, hash, out, err) \
    CELP__STMT_START \
        CELP__INIT((err), map_find_k); \
        \
        *(out) = NULL; \
        CELP__REQUIRE((map)->buckets.count > 0, CELP_ERR_OOB); \
        /* celp_bool _found = CELP_FALSE; */ \
        celp__ll_foreach(&(map)->buckets.items[(hash)], _bucket) {\
            if (CELP_COMPARE(_bucket->data.key, (k)) == 0) { \
                *(out) = _bucket; \
                /* _found = CELP_TRUE; */ \
                break; \
            } \
        } \
        /* maybe should make a CELP_WARN for this sort of stuff */ \
        /* if (!_found) CELP_TRACE(0, "didnt find the node within the bucket..."); */ \
        CELP__END(); \
    CELP__STMT_END

#define celp__map_insert(map, k, v, err) \
    CELP__STMT_START \
        CELP__INIT((err), map_insert); \
        \
        _map_k_t((map)) _k = (k); \
        celp_u32 _h = celp__map_get_hash((map), _k); \
        _map_bucket_node_t((map)) _node; \
        celp__map_find_k((map), _k, _h, &_node, celp__err); \
        CELP__PROPOGATE(); \
        \
        if (_node != NULL) { \
            _node->data.value = (v); \
        } else { \
            _map_kv_t((map)) _kv = \
                { .key = (_k), .value = (v) }; \
            \
            celp__ll_add_last(&((map)->buckets.items[_h]), _kv, celp__err); \
            CELP__PROPOGATE(); \
            \
            (map)->count++; \
        } \
        CELP__END(); \
    CELP__STMT_END

// assumes the value can be incremented
// if the key isnt already in the map it assigns value 1
#define celp__map_increment(map, k, err) \
    CELP__STMT_START \
        CELP__INIT((err), map_increment); \
        \
        _map_k_t((map)) _k = (k); \
        celp_u32 _h = celp__map_get_hash((map), _k); \
        _map_bucket_node_t((map)) _node; \
        celp__map_find_k((map), _k, _h, &_node, celp__err); \
        CELP__PROPOGATE(); \
        \
        if (_node != NULL) { \
            _node->data.value++; \
        } else { \
            _map_kv_t((map)) _kv = \
                { .key = (_k), .value = 1 }; \
            \
            celp__ll_add_last(&((map)->buckets.items[_h]), _kv, celp__err); \
            CELP__PROPOGATE(); \
            \
            (map)->count++; \
        } \
        CELP__END(); \
    CELP__STMT_END

#define celp__map_contains(map, k, err) \
    CELP__EXPR_START \
        CELP__INIT((err), map_contains, celp_bool); \
        CELP__REQUIRE((map)->buckets.capacity > 0, CELP_ERR_EMPTY); \
        \
        _map_k_t((map)) _k = (k); \
        celp_u32 _h = celp__map_get_hash((map), _k); \
        _map_bucket_node_t((map)) _node; \
        celp__map_find_k((map), _k, _h, &_node, celp__err); \
        CELP__PROPOGATE(); \
        \
        CELP__RETURN(_node != NULL); \
    CELP__EXPR_END

#define celp__map_get(map, k, dval, err) \
    CELP__EXPR_START \
        CELP__INIT((err), map_get, CELP_TYPEOF((dval))); \
        \
        _map_k_t((map)) _k = (k); \
        celp_u32 _h = celp__map_get_hash((map), _k); \
        _map_bucket_node_t((map)) _node; \
        \
        celp__map_find_k((map), _k, _h, &_node, celp__err); \
        CELP__PROPOGATE(); \
        \
        if (_node != NULL) { \
            celp__return_val = _node->data.value; \
        } else { \
            celp__return_val = (dval); \
        } \
        CELP__RETURN(); \
    CELP__EXPR_END

#define celp__map_remove(map, k, err) \
    CELP__EXPR_START \
        CELP__INIT((err), map_remove, _map_v_t((map))); \
        CELP__REQUIRE((map)->count > 0, CELP_ERR_EMPTY); \
        \
        _map_k_t((map)) _k = (k); \
        celp_u32 _h = celp__map_get_hash((map), _k); \
        _map_bucket_node_t((map)) _node; \
        celp__map_find_k((map), _k, _h, &_node, celp__err); \
        CELP__PROPOGATE(); \
        \
        if (_node != NULL) { \
            celp__return_val = _node->data.value; \
            celp__ll_remove_node(&((map)->buckets.items[_h]), \
                                 _node, celp__err); \
            CELP__PROPOGATE(); \
            (map)->count--; \
        } \
        CELP__RETURN(); \
    CELP__EXPR_END

#define celp__map_free(map, err) \
    CELP__STMT_START \
        CELP__INIT((err), map_free); \
        CELP__REQUIRE((map) != NULL, CELP_ERR_ARG); \
        \
        celp_da_foreach(&(map)->buckets, _b) { \
            celp__ll_free(_b, celp__err); \
            CELP__PROPOGATE(); \
        } \
        celp__da_free(&(map)->buckets, NULL); \
        celp__map_clear((map)); \
        \
        CELP__END(); \
    CELP__STMT_END

/* <<<<<<<< celp hash map public api >>>>>>>> */
#define celp_map_is_empty(map) \
    ((map)->count == 0)

#define celp_map_init(map, ...) \
    celp__map_init(\
            (map), \
            CELP_ERR_OPT(__VA_ARGS__))

#define celp_map_insert(map, k, v, ...) \
    celp__map_insert(\
            (map), (k), (v), \
            CELP_ERR_OPT(__VA_ARGS__))

#define celp_map_increment(map, k, ...) \
    celp__map_increment(\
            (map), (k), \
            CELP_ERR_OPT(__VA_ARGS__))

#define celp_map_contains(map, k, ...) \
    celp__map_contains(\
            (map), (k), \
            CELP_ERR_OPT(__VA_ARGS__))

#define celp_map_get(map, k, dval, ...) \
    celp__map_get(\
            (map), (k), (dval), \
            CELP_ERR_OPT(__VA_ARGS__))

#define celp_map_remove(map, k, ...) \
    celp__map_remove(\
            (map), (k), \
            CELP_ERR_OPT(__VA_ARGS__))

#define celp_map_free(map, ...) \
    celp__map_free(\
            (map), \
            CELP_ERR_OPT(__VA_ARGS__))

#define celp_map_foreach(map, iter) \
    celp_da_foreach(&(map)->buckets, _b) \
        celp_ll_foreach(_b, iter)

#define celp_map_info(map) \
    CELP__STMT_START \
        CELP_INFO("Map at: %p, Capacity: %zu, Count: %zu", \
             (map), (map)->buckets.capacity, (map)->count); \
    CELP__STMT_END


/* celp string */
celp_da(char);
typedef celp_da_char_t celp_str_t;

CELP_PRIVIN celp_bool 
celp__str_eq_raw(celp_ccharp a, celp_usize a_count,
                 celp_ccharp b, celp_usize b_count)
{
    return a_count == b_count && memcmp(a, b, a_count) == 0;
}

CELP_PRIVIN celp_bool 
celp__str_eq_str(const celp_str_t *a, const celp_str_t *b)
{
    return celp__str_eq_raw(a->items, a->count, b->items, b->count);
}

CELP_PRIVIN celp_bool 
celp__str_eq_cstr(const celp_str_t *a, celp_ccharp b)
{
    return celp__str_eq_raw(a->items, a->count, b, strlen(b));
}

#define celp_str_eq(a, b) \
    _Generic((b), \
        celp_str_t:  celp__str_eq_str, \
        celp_ccharp: celp__str_eq_cstr, \
        celp_charp : celp__str_eq_cstr \
    )((a), (b))

CELP_DEF celp_str_t
celp__str(
        celp_ccharp chars,
        celp_err_t *err);

CELP_DEF void
celp__str_append_n(
        celp_str_t *str,
        celp_ccharp c,
        celp_usize n,
        celp_err_t *err);

CELP_DEF void
celp__str_append(
        celp_str_t *str,
        celp_ccharp c,
        celp_err_t *err);

CELP_DEF celp_str_t
celp__str_file(
        celp_ccharp path,
        celp_err_t *err);

#define celp_str(chars, ...) \
    celp__str(\
            (chars), \
            CELP_ERR_OPT(__VA_ARGS__))

#define celp_str_init(str) \
    celp__da_clear((str))

#define celp_str_append_n(str, c, n, ...) \
    celp__str_append_n(\
            (str), (c), (n), \
            CELP_ERR_OPT(__VA_ARGS__))

#define celp_str_append(str, c, ...) \
    celp__str_append(\
            (str), (c), \
            CELP_ERR_OPT(__VA_ARGS__))

#define celp_str_file(path, ...) \
    celp__str_file(\
            (path), \
            CELP_ERR_OPT(__VA_ARGS__))

#define celp_str_free(str, err) \
    celp_da_free((str), (err))

/* celp string view */
typedef struct celp_strv_s {
    celp_ccharp items;
    celp_usize count;
} celp_strv_t;

CELP_PRIVIN celp_bool 
celp__strv_eq_strv(const celp_strv_t a,
                   const celp_strv_t b)
{
    return celp__str_eq_raw(a.items, a.count, b.items, b.count);
}

CELP_PRIVIN celp_bool 
celp__strv_eq_cstr(const celp_strv_t a, celp_ccharp b)
{
    return celp__str_eq_raw(a.items, a.count, b, strlen(b));
}

#define celp_strv_eq(a, b) \
    _Generic((b), \
        celp_strv_t: celp__strv_eq_strv, \
        celp_ccharp: celp__strv_eq_cstr, \
        celp_charp : celp__strv_eq_cstr \
    )((a), (b))

CELP_DEF celp_strv_t
celp_strv_cstr_n(
        celp_ccharp c,
        celp_usize n);

CELP_DEF celp_strv_t
celp_strv_cstr(
        celp_ccharp c);

CELP_DEF celp_strv_t
celp_strv(
        const celp_str_t *str);

CELP_DEF celp_strv_t
celp_strv_n(
        const celp_str_t *str,
        celp_usize n);

CELP_DEF celp_strv_t
celp_strv_slice(
        const celp_str_t *str,
        celp_usize start,
        celp_usize n);

CELP_DEF void
celp_strv_print(
        celp_strv_t view);

#define CELP_LAST_ERR_PRINT_BUF_SIZE 256
CELP_PRIVIN void
celp_last_err_print(void)
{
    celp_err_t err = celp__last_err.err_code;
    bool ok = CELP_OK(err);
    
    celp_str_t fmt = celp_str("%s"); 
    (ok) ?  celp_str_append(&fmt, "\n") :
            celp_str_append(&fmt, " %s::%s::%zu");

    celp_strv_t fmtview = celp_strv(&fmt);
    celp_log(0, CELP_LOG_INFO_ARGS, "[LAST ERR] ",
              fmtview.items,
              celp_err_to_str(err),
              celp__last_err.file,
              celp__last_err.func,
              celp__last_err.line);
}

/* celp arena allocator */
typedef struct celp_region_s {
    void *buffer;
    celp_usize offset;
    celp_usize capacity;
    celp_link_t link;
} celp_region_t;

typedef celp_links_t celp_arena_t;

CELP_DEF celp_arena_t*
celp__arena_create(
        celp_usize size,
        celp_err_t *err);

CELP_DEF void
celp_arena_free(
        celp_arena_t *arena);

CELP_DEF void*
celp__arena_alloc(
        celp_arena_t *arena,
        celp_usize size,
        celp_err_t *err);

CELP_PRIVIN void
celp_arena_reset(celp_arena_t *arena)
{
    celp_links_foreach(arena, rlink) {
        celp_region_t *region = celp_link_part_of(rlink, celp_region_t, link);
        region->offset = 0;
    }
}

#define celp_arena_create(s, ...) \
    celp__arena_create(\
            (s), \
            CELP_ERR_OPT(__VA_ARGS__))

#define celp_arena_alloc(arena, s, ...) \
    celp__arena_alloc(\
            (arena), (s), \
            CELP_ERR_OPT(__VA_ARGS__))

#define CELP__REGION_LAST(a) \
    (celp_link_part_of((a)->tail.prev, celp_region_t, link))

/* Testing */
#ifdef CELP_TEST

#define CELP_EXPECT(cond) \
    CELP__STMT_START \
        celp_test_assertions++; \
        if (!(cond)) { \
            celp_test_result = CELP_TEST_RESULT_FAIL; \
            celp_test_result_worst = CELP_TEST_RESULT_FAIL; \
            celp_log(0, CELP_LOG_KIND_ERROR, CELP_FFL, stderr, \
                     CELP_LOG_COLOR_ERROR, "[FAILURE] ", \
                     "(%s)\n", CELP_STRINGIFY(cond)); \
        } \
    CELP__STMT_END

#define CELP_EXPECT_EQ(x, y)  CELP_EXPECT((x) == (y))
#define CELP_EXPECT_NEQ(x, y) CELP_EXPECT((x) != (y))

/* forceful expect */
#define CELP_EXPECTF(cond) \
    CELP__STMT_START \
        CELP_EXPECT(cond); \
        if (celp_test_result == CELP_TEST_RESULT_FAIL) { \
            exit(1); \
        } \
    CELP__STMT_END

#define CELP_EXPECTF_EQ(x, y)  CELP_EXPECTF((x) == (y))
#define CELP_EXPECTF_NEQ(x, y) CELP_EXPECTF((x) != (y))


// can use this as a return type from a test func
typedef enum celp_test_result_e {
    CELP_TEST_RESULT_PASS,
    CELP_TEST_RESULT_FAIL,
} celp_test_result_t;

CELP_MAYBE_UNUSED CELP_PRIVATE celp_test_result_t celp_test_result = CELP_TEST_RESULT_PASS;
CELP_MAYBE_UNUSED CELP_PRIVATE celp_test_result_t celp_test_result_worst = CELP_TEST_RESULT_PASS;
CELP_MAYBE_UNUSED CELP_PRIVATE celp_u32 celp_test_runs = 0;
CELP_MAYBE_UNUSED CELP_PRIVATE celp_u32 celp_test_passes = 0;
CELP_MAYBE_UNUSED CELP_PRIVATE celp_u32 celp_test_fails = 0;
CELP_MAYBE_UNUSED CELP_PRIVATE celp_u32 celp_test_assertions = 0;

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

CELP_MAYBE_UNUSED CELP_PRIVATE celp_test_suite_t *celp_test_suite_curr;

#define CELP_TESTCASE_NAME(x)        CELP_SUFFIX(celp__testcase, x)
#define CELP_TESTCASE_NAME_PRIV(x)   CELP_CAT(_, CELP_TESTCASE_NAME(x))
#define CELP_TEST_SETUP_NAME(x)      CELP_SUFFIX(celp__test_setup, x)
#define CELP_TEST_TEARDOWN_NAME(x)   CELP_SUFFIX(celp__test_teardown, x)
#define CELP_TEST_SUITE_NAME(x)      CELP_SUFFIX(celp__test_suite, x)
#define CELP_TEST_SUITE_FUNC_NAME(x) CELP_SUFFIX(CELP_TEST_SUITE_NAME(x) ,func)

#define CELP_TESTCASE(x)             void CELP_TESTCASE_NAME(x)(void)
#define CELP_TEST_SETUP(x)           void CELP_TEST_SETUP_NAME(x)(void)
#define CELP_TEST_TEARDOWN(x)        void CELP_TEST_TEARDOWN_NAME(x)(void)
#define CELP_TEST_SUITE(x)           CELP_PRIVIN celp_test_suite_t*\
                                     CELP_TEST_SUITE_FUNC_NAME(x)(void)

#define CELP_TEST_SUITE_START(s) \
    CELP_TEST_SUITE(s) { \
        celp_test_suite_t *CELP_TEST_SUITE_NAME(s) = \
            CELP_MALLOC(sizeof(celp_test_suite_t)); \
        CELP_TEST_SUITE_NAME(s)->name = CELP_STRINGIFY(s); \
        CELP_TEST_SUITE_NAME(s)->setup = NULL; \
        CELP_TEST_SUITE_NAME(s)->teardown = NULL; \
        celp_links_init(&CELP_TEST_SUITE_NAME(s)->tests); \
        if (celp_test_suite_curr != CELP_TEST_SUITE_NAME(s)) \
            celp_test_suite_curr = CELP_TEST_SUITE_NAME(s); \
        
#define CELP_TEST_SUITE_ADD_SETUP(t) \
        celp_test_suite_curr->setup = &(CELP_TEST_SETUP_NAME(t));

#define CELP_TEST_SUITE_ADD_TEARDOWN(t) \
        celp_test_suite_curr->teardown = &(CELP_TEST_TEARDOWN_NAME(t));

#define CELP_TEST_SUITE_ADD_TEST(t) \
        CELP_PRIVATE celp_testcase_t CELP_TESTCASE_NAME_PRIV(t) = {\
            .name =     CELP_STRINGIFY(t), \
            .testcase = &CELP_TESTCASE_NAME(t), \
            .result =   CELP_TEST_RESULT_PASS, \
        }; \
        celp_links_add(&celp_test_suite_curr->tests, \
                       &CELP_TESTCASE_NAME_PRIV(t).link);

#define CELP_TEST_SUITE_END(s) \
        return CELP_TEST_SUITE_NAME(s); \
    }

#define CELP_TEST_SUITE_RUN(s) \
    celp_test_suite_t *CELP_TEST_SUITE_NAME(s) = \
        CELP_TEST_SUITE_FUNC_NAME(s)();\
    if (CELP_TEST_SUITE_NAME(s)->setup) \
        CELP_TEST_SUITE_NAME(s)->setup(); \
    celp_links_foreach(&CELP_TEST_SUITE_NAME(s)->tests, celp__test_link) { \
        celp_testcase_t *celp__test = celp_link_part_of(celp__test_link, \
                                                        celp_testcase_t, \
                                                        link); \
        celp_test_result = CELP_TEST_RESULT_PASS; \
        celp__test->testcase(); \
        celp_test_runs++; \
        celp__test->result = celp_test_result; \
        (celp__test->result==CELP_TEST_RESULT_FAIL) ? \
            celp_test_fails++ : celp_test_passes++; \
    } \
    if (CELP_TEST_SUITE_NAME(s)->teardown) \
        CELP_TEST_SUITE_NAME(s)->teardown(); \

#define CELP_TEST_SUITE_REPORT(s) \
    celp_log(0, CELP_LOG_INFO_ARGS, \
             "[TEST_SUITE] ", "%s", CELP_TEST_SUITE_NAME(s)->name); \
    celp_links_foreach(&CELP_TEST_SUITE_NAME(s)->tests, celp__test_link) { \
        celp_testcase_t *celp__test = celp_link_part_of(celp__test_link, \
                                                        celp_testcase_t, \
                                                        link); \
        celp_b8 fail = (celp__test->result==CELP_TEST_RESULT_FAIL); \
        celp_log(0, CELP_LOG_KIND_INFO, CELP_FFL_NULL, stdout, \
                (fail) ? CELP_COLOR_RED : CELP_COLOR_GREEN, \
                "\t[TESTCASE] ", "%s %s", celp__test->name, \
                (fail) ? "[FAIL]" : "[PASS]"); \
    } \
    celp_log(0, CELP_LOG_INFO_ARGS, \
            "[REPORT] ", "RUNS: %d - PASSED: %d - FAILED: %d" \
            " - ASSERTIONS: %d\n", \
            celp_test_runs, celp_test_passes, celp_test_fails, \
            celp_test_assertions); \

#define CELP_TEST_SUITE_DESTROY(s) \
    CELP_FREE(CELP_TEST_SUITE_NAME(s)); \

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
CELP_PRIVATE celp_profiler_t celp_profiler;

#define CELP_PROFILE_NAME(p) CELP_SUFFIX(celp__profile, p)

#define celp__count_map(p) \
    CELP_PROFILE_NAME(p).stats.count_map

#define celp__time_map(p) \
    CELP_PROFILE_NAME(p).stats.time_map

#define CELP_PROFILE_CREATE(p, par) \
   CELP_PRIVATE celp_profile_t CELP_PROFILE_NAME(p) = { \
        .name = CELP_STRINGIFY(p), \
        .parent = (par), \
    }; \
    celp__map_init(&celp__count_map(p), NULL); \
    celp__map_init(&celp__time_map(p), NULL); \
    celp__da_append(&celp_profiler, &CELP_PROFILE_NAME(p), NULL); \

#define CELP_PROFILE_PARENT_SET(p, par) \
    CELP__STMT_START \
        CELP_PROFILE_NAME(p).parent = (par); \
    CELP__STMT_END

#define CELP_PROFILE_GET(name) \
    (&celp__profile_##name)

#define CELP_PROFILE_PARENT(par) CELP_PROFILE_GET(par)

#define CELP_PROFILE_START(p) \
    CELP__STMT_START \
        CELP_PROFILE_NAME(p).stats.last = celp_time_now(); \
        CELP_PROFILE_NAME(p).stats.elapsed = 0; \
    CELP__STMT_END

#define CELP_PROFILE_ELAPSED(p) \
    CELP_PROFILE_NAME(p).stats.elapsed

#define CELP_PROFILE_COUNT_ADD(p, k) \
    CELP__STMT_START \
        celp__map_increment(&celp__count_map(p), CELP_STRINGIFY(k), NULL); \
    CELP__STMT_END

#define CELP_PROFILE_COUNT_SET(p, k, v) \
    CELP__STMT_START \
        celp__map_insert(&celp__count_map(p), CELP_STRINGIFY(k), (v), NULL); \
    CELP__STMT_END

#define CELP_PROFILE_COUNT_GET(p, k) \
    CELP__EXPR_START \
        celp__map_get(&celp__count_map(p), CELP_STRINGIFY(k), 0, NULL); \
     CELP__EXPR_END

#define CELP_PROFILE_TIME_SET(p, k, t, s) \
    CELP__STMT_START \
        celp_profile_time_t _t = { \
            .time = (t), \
            .suffix = (s), \
        }; \
        celp__map_insert(&celp__time_map(p), CELP_STRINGIFY(k), _t, NULL); \
    CELP__STMT_END

#define CELP_PROFILE_TIME_GET(p, k) \
    CELP__EXPR_START \
        celp_profile_time_t _t = \
            celp__map_get(&celp__time_map(p), CELP_STRINGIFY(k), \
                          (celp_profile_time_t){0}, NULL); \
        \
        _t.time; \
    CELP__EXPR_END

#define CELP_PROFILE_END(p) \
    CELP__STMT_START \
        CELP_PROFILE_NAME(p).stats.elapsed += celp_time_now() - \
                                           CELP_PROFILE_NAME(p).stats.last; \
    CELP__STMT_END

#define CELP__PROFILE_MAX_TABS 16

CELP_PRIVATE void
celp__profile_report(celp_profile_t *profile,
                     celp_u8 depth)
{
    char tab[CELP__PROFILE_MAX_TABS];
    memset(tab, '\t', depth);
    tab[depth] = '\0';

    celp_log(0, CELP_LOG_INFO_ARGS, "", 
            "%s[%s]",
             tab, profile->name);

    celp_map_foreach(&profile->stats.count_map, count) {
        celp_log(0, CELP_LOG_INFO_ARGS, "", 
                 "\t%s%s: %.3f",
                 tab, count->data.key, count->data.value);
        }

    celp_map_foreach(&profile->stats.time_map, time) {
        celp_log(0, CELP_LOG_INFO_ARGS, "", 
                 "\t%s%s: %f%s",
                 tab, time->data.key, time->data.value.time, time->data.value.suffix);
        }
    CELP_BREAK(0);

    celp_da_foreach(&celp_profiler, p) {
        celp_profile_t *child = *p;
        if (child->parent == profile) {
            celp__profile_report(child, depth+1);
        }
    }
}

#define CELP_PROFILE_REPORT(p) \
    celp__profile_report(&CELP_PROFILE_NAME(p), 0)

#define CELP_PROFILE_FREE(p) \
    celp__da_free(&celp_profiler, NULL); \
    celp__map_free(&celp__count_map(p), NULL); \
    celp__map_free(&celp__time_map(p), NULL); \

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
#define celp__v2(T)  CELP_SUFFIX(celp_v2, T)
#define celp_v2_s(T) CELP_STRUCT(celp__v2(T))
#define celp_v2_t(T) CELP_TYPE(celp__v2(T))

#define celp_v2(T) \
    typedef union celp_v2_s(T) { \
        struct { \
            T x, y; \
        }; \
        T vs[2]; \
    } celp_v2_t(T); 

#define celp_v2_add(v1, v2) \
CELP__EXPR_START \
    CELP_TYPEOF((v1)) _v_out = { \
        .x = (v1).x + (v2).x, \
        .y = (v1).y + (v2).y \
    }; \
    _v_out; \
CELP__EXPR_END

#define celp_v2_sub(v1, v2) \
CELP__EXPR_START \
    CELP_TYPEOF((v1)) _v_out = { \
        .x = (v1).x - (v2).x, \
        .y = (v1).y - (v2).y \
    }; \
    _v_out; \
CELP__EXPR_END

#define celp_v2_dot(v1, v2)   (((v1).x * (v2).x) + ((v1).y * (v2).y))

#define celp_v2_cross(v1, v2) (((v1).x * (v2).y) - ((v1).y * (v2).x))

#define celp_v2_scale(v, s) \
CELP__EXPR_START \
    CELP_TYPEOF((v)) _v_out = { \
        .x = (v).x * (s), \
        .y = (v).y * (s) \
    }; \
    _v_out; \
CELP__EXPR_END

/* Vector3 */
#define celp__v3(T) CELP_SUFFIX(celp_v3, T)
#define celp_v3_s(T) CELP_STRUCT(celp__v3(T))
#define celp_v3_t(T) CELP_TYPE(celp__v3(T))

#define celp_v3(T) \
    typedef union celp_v3_s(T) { \
        struct { \
            T x, y, z; \
        }; \
        T vs[3]; \
    } celp_v3_t(T);

#define celp_v3f_str(v) "{ %f, %f, %f }", (v).x, (v).y, (v).z

#define celp_v3_min(v1, v2) \
CELP__EXPR_START \
    CELP_TYPEOF((v1)) _v_out = { \
        .x = CELP_MIN((v1).x, (v2).x), \
        .y = CELP_MIN((v1).y, (v2).y), \
        .z = CELP_MIN((v1).z, (v2).z), \
    }; \
    _v_out; \
 CELP__EXPR_END

#define celp_v3_max(v1, v2) \
CELP__EXPR_START \
    CELP_TYPEOF((v1)) _v_out = { \
        .x = CELP_MAX((v1).x, (v2).x), \
        .y = CELP_MAX((v1).y, (v2).y), \
        .z = CELP_MAX((v1).z, (v2).z), \
    }; \
    _v_out; \
 CELP__EXPR_END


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
CELP__EXPR_START \
   CELP_TYPEOF((v1)) _v_out = { \
       .x = (v1).x + (v2).x, \
       .y = (v1).y + (v2).y, \
       .z = (v1).z + (v2).z\
   }; \
   _v_out; \
CELP__EXPR_END

#define celp_v3_sub(v1, v2) \
CELP__EXPR_START \
    CELP_TYPEOF((v1)) _v_out = { \
        .x = (v1).x - (v2).x, \
        .y = (v1).y - (v2).y, \
        .z = (v1).z - (v2).z\
    }; \
    _v_out; \
CELP__EXPR_END

#define celp_v3_mul(v1, v2) \
CELP__EXPR_START \
    CELP_TYPEOF((v1)) _v_out = { \
        .x = (v1).x * (v2).x, \
        .y = (v1).y * (v2).y, \
        .z = (v1).z * (v2).z\
    }; \
    _v_out; \
CELP__EXPR_END

#define celp_v3_div(v1, v2) \
CELP__EXPR_START \
    CELP_ASSERT(!celp_v3_contains_zero((v2))); \
    CELP_TYPEOF((v1)) _v_out = { \
        .x = (v1).x / (v2).x, \
        .y = (v1).y / (v2).y, \
        .z = (v1).z / (v2).z\
    }; \
    _v_out; \
CELP__EXPR_END

#define celp_v3_dot(v1, v2) \
CELP__EXPR_START \
    CELP_TYPEOF((v1).x) _ret = ((v1).x * (v2).x) + \
                          ((v1).y * (v2).y) + \
                          ((v1).z * (v2).z);  \
    _ret; \
 CELP__EXPR_END

#define celp_v3_scale(v, s) \
CELP__EXPR_START \
    CELP_TYPEOF((v)) _v_out = { \
        .x = (v).x * (s), \
        .y = (v).y * (s), \
        .z = (v).z * (s) \
    }; \
    _v_out; \
CELP__EXPR_END

#define celp_v3_cross(v1, v2) \
CELP__EXPR_START \
    CELP_TYPEOF((v1)) _v_out = { \
        .x = ((v1).y * (v2).z) - ((v1).z * (v2).y), \
        .y = ((v1).z * (v2).x) - ((v1).x * (v2).z), \
        .z = ((v1).x * (v2).y) - ((v1).y * (v2).x) \
    }; \
    _v_out; \
CELP__EXPR_END

#define celp_v3_len(v) \
    sqrtf(celp_v3_dot((v), (v)))

#define celp_v3_norm(v) \
CELP__EXPR_START \
    CELP_TYPEOF((v)) _v_out = {0}; \
    celp_f32 _len = celp_v3_len((v));  \
    CELP_TYPEOF((v)) _v_len = {_len, _len, _len}; \
    _v_out = celp_v3_div((v), _v_len); \
    _v_out; \
CELP__EXPR_END

#define celp_v3_dist_sq(v1, v2) \
CELP__EXPR_START \
     CELP_TYPEOF((v1).x) _ret = (((v2).x - (v1).x) * ((v2).x - (v1).x) + \
                            ((v2).y - (v1).y) * ((v2).y - (v1).y) + \
                            ((v2).z - (v1).z) * ((v2).z - (v1).z));  \
     \
     _ret; \
CELP__EXPR_END

#define celp_v3_dist(v1, v2) \
CELP__EXPR_START \
    CELP_TYPEOF((v1).x) _ret = sqrtf(celp_v3_dist_sq((v1), (v2))); \
    _ret; \
 CELP__EXPR_END

/* Vector4 */
#define celp__v4(T)  CELP_SUFFIX(celp_v4, T)
#define celp_v4_t(T) CELP_TYPE(celp__v4(T))
#define celp_v4_s(T) CELP_STRUCT(celp__v4(T))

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
CELP__EXPR_START \
    celp_v4_t(T) _v_out = {(v).x, (v).y, (v).z, 1}; \
    _v_out; \
CELP__EXPR_END

#define celp_v4_norm(v) \
CELP__EXPR_START \
    CELP_ASSERT((v).w != 0); \
    CELP_TYPEOF((v)) _v_out = {(v).x/(v).w, (v).y/(v).w, \
                          (v).z/(v).w, (v).w/(v).w}; \
    _v_out; \
CELP__EXPR_END

#define celp_v4_to_v3(v, T) \
CELP__EXPR_START \
    celp_v3_t(T) _v_out = {(v).x, (v).y, (v).z}; \
    _v_out; \
CELP__EXPR_END

#define celp_v4_dot(v1, v2) \
CELP__EXPR_START \
    CELP_TYPEOF((v1).x) _out = (((v1).x*(v2).x) + \
                           ((v1).y*(v2).y) + \
                           ((v1).z*(v2).z) + \
                           ((v1).w*(v2).w)); \
    _out; \
CELP__EXPR_END

/* Matrix4 */
#define celp__m4(T)  CELP_SUFFIX(celp_m4, T)
#define celp_m4_s(T) CELP_STRUCT(celp__m4(T))
#define celp_m4_t(T) CELP_TYPE(celp__m4(T))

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
CELP__EXPR_START \
    CELP_TYPEOF((_v)) __v = (_v); \
    CELP_TYPEOF(__v.x) _out[4] = {0}; \
    for (celp_u8 _row_idx = 0; _row_idx < 4; _row_idx++) { \
        CELP_TYPEOF(__v) _row = {(m).v[_row_idx][0],  \
                            (m).v[_row_idx][1],  \
                            (m).v[_row_idx][2],  \
                            (m).v[_row_idx][3]}; \
        _out[_row_idx] = celp_v4_dot(_row, __v); \
    } \
    (CELP_TYPEOF(__v)){_out[0], _out[1], _out[2], _out[3]}; \
CELP__EXPR_END

#define celp_m4_mul(m1, m2) \
CELP__EXPR_START \
    CELP_TYPEOF((m1)) _out = {0}; \
    for (celp_u8 _i = 0; _i < 4; _i++) { \
        for (celp_u8 _j = 0; _j < 4; _j++) { \
        CELP_TYPEOF((m1).v[0][0]) _sum = 0; \
        for (celp_u8 _k = 0; _k < 4; _k++) { \
            _sum += (m1).v[_i][_k] * (m2).v[_k][_j]; \
        } \
        _out.v[_i][_j] = _sum; \
        } \
    } \
    _out; \
CELP__EXPR_END

#define celp_v4_trans(v, t) \
    celp_m4_v4_mul(celp_m4_trans((t)), (v))

#define celp_v3_trans(v, t) \
    celp_v4_to_v3(celp_v4_trans(celp_v3_to_v4((v), CELP_TYPEOF((v).x)), (t)), CELP_TYPEOF((v).x))

#define celp_v4_scale(v, s) \
    celp_m4_v4_mul(celp_m4_scale((s)), (v))

#define celp_v4_scalev(v, s) \
    celp_m4_v4_mul(celp_m4_scalev((s)), (v))

#endif //CELP_MATH

#ifdef CELP_IMPLEMENTATION

celp_err_info_t celp__last_err = {
    .err_code = CELP_ERR_OK,
    .file = "",
    .func = "",
    .line = 0,
};

/* celp arena*/
#define CELP_REGION_ALIGN 8

CELP_PRIVATE CELP_INLINE celp_usize 
celp__region_align(celp_usize val, celp_usize align)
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

CELP_DEF celp_region_t*
celp__region_create(celp_usize size, celp_err_t *err)
{
    CELP__INIT(err, region_create, celp_region_t*);

    celp_usize header = celp__region_align(sizeof(celp_region_t), CELP_REGION_ALIGN);
    celp_region_t *region = CELP_MALLOC(header + size);
    CELP__REQUIRE(region != NULL, CELP_ERR_ALLOC);

    region->buffer = (celp_u8 *)region + header;
    region->capacity = size;
    region->offset = 0;

    CELP__FUNC_RETURN(region);
}

CELP_DEF celp_arena_t*
celp__arena_create(celp_usize size, celp_err_t *err)
{
    CELP__INIT_CLEAN(err, arena_create, celp_arena_t*);

    celp_arena_t *arena = CELP_MALLOC(sizeof(celp_arena_t)); 
    CELP__REQUIRE(arena != NULL, CELP_ERR_ALLOC);

    celp_region_t *region = celp__region_create(size, celp__err);
    CELP__PROPOGATE_CLEAN();

    celp_links_init(arena);
    celp_links_add(arena, &region->link);

    celp__return_val = arena;

    CELP__CLEAN {
        if (arena != NULL) free(arena);
    }

    CELP__FUNC_RETURN();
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
celp__arena_alloc(celp_arena_t *arena, celp_usize size, celp_err_t *err)
{
    CELP__INIT(err, arena_alloc, void*);

    celp_region_t *region = CELP__REGION_LAST(arena);
    celp_usize offset = celp__region_align(region->offset, CELP_REGION_ALIGN);

    if (offset > region->capacity || size > region->capacity - offset) {
        celp_usize cap = CELP_MAX(region->capacity, size);
        region = celp__region_create(cap, celp__err);
        CELP__PROPOGATE();

        region->offset = 0;
        celp_links_add(arena, &region->link);
    }
    void *ret = (celp_u8 *)region->buffer + offset;
    region->offset = size + offset;

    CELP__FUNC_RETURN(ret);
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

#ifdef CELP_LOG_MODE_ALL
    #define CELP_LOG_MODE_INFO
    #define CELP_LOG_MODE_ERROR
    #define CELP_LOG_MODE_DEBUG
    #define CELP_LOG_MODE_TRACE
    #define CELP_LOG_MODE_WARN
#endif
#ifndef CELP_LOG_PRIORITY
    #define CELP_LOG_PRIORITY 0
#endif

CELP_DEF void 
celp__log(celp_u8        priority,
         celp_log_kind_t kind,
         celp_ccharp     file,
         celp_ccharp     func,
         celp_u32        line,
         FILE           *out, 
         celp_charp      buff,
         celp_u32        buff_size,
         celp_color_t    col,
         celp_ccharp     tag,
         const char*     fmt_string,
         ...)
{
    if (priority > CELP_LOG_PRIORITY) return;

    celp_bool trace = CELP_FALSE;
    switch(kind) {
        case CELP_LOG_KIND_INFO:
            #ifdef CELP_LOG_MODE_INFO
                break;
            #endif 
            return;
        case CELP_LOG_KIND_ERROR:
            #ifdef CELP_LOG_MODE_ERROR
                trace = CELP_TRUE;
                break;
            #endif 
            return;
        case CELP_LOG_KIND_DEBUG:
            #ifdef CELP_LOG_MODE_DEBUG
                break;
            #endif 
            return;
        case CELP_LOG_KIND_TRACE:
            #ifdef CELP_LOG_MODE_TRACE
                trace = CELP_TRUE;
                break;
            #endif 
            return;
        case CELP_LOG_KIND_WARN:
            #ifdef CELP_LOG_MODE_WARN
                break;
            #endif
            return;
        case CELP_LOG_KIND_NONE:
            trace = CELP_TRUE;
            break;
        default:
            CELP_UNREACHABLE("celp log default reached");
    }

    va_list args;
    va_list args_buf;
    va_start(args, fmt_string); 
    char fmt_str_trace[1024];
    celp_str_t tag_str = {0};
    if (buff) va_copy(args_buf, args);

    if (tag) {
        char tag_color[CELP_LOG_COLOR_MAX_LEN];
        snprintf(tag_color,
                 sizeof(tag_color),
                 CELP_LOG_COLOR_FMT,
                 CELP_LOG_COLOR_ARG(col));
        tag_str = celp_str(tag_color);
        celp_str_append(&tag_str, tag);
        celp_str_append(&tag_str, CELP_LOG_COLOR_RESET);
        //celp_strv_print(celp_strv(&tag_str));
    }
    if (trace) {
        snprintf(fmt_str_trace, 424, "%s:%s:%d\n\t",
                 file, func, line);
        strncat(fmt_str_trace, fmt_string, 600);
        fmt_string = fmt_str_trace;
    }
    if (out) {
        if (tag_str.items) fputs(tag_str.items, out);
        if (fmt_string)    vfprintf(out, fmt_string, args); 
        fputc('\n', out);
    }
    if (buff) {
        vsnprintf(buff, buff_size, fmt_string, args_buf);
        va_end(args_buf);
    }
    va_end(args);
    celp_str_free(&tag_str, NULL);
}

/* strings */
CELP_DEF celp_str_t
celp__str(celp_ccharp chars, celp_err_t *err)
{
    CELP__INIT(err, str, celp_str_t);

    celp_str_t str;
    celp__da_clear(&str);
    celp_usize str_len = strlen(chars);

    celp__da_reserve(&str, str_len + 1, celp__err);
    CELP__PROPOGATE();

    memcpy(str.items, chars, str_len + 1); /*chars[str_len] = '\0'*/
    str.count = str_len;

    CELP__FUNC_RETURN(str);
}


CELP_DEF void 
celp__str_append_n(celp_str_t *str,
                   celp_ccharp c,
                   celp_usize n,
                   celp_err_t *err)
{
    CELP__INIT(err, str_append_n);

    celp_da_append_n(str, c, n, celp__err);
    CELP__PROPOGATE();

    celp__da_reserve(str, str->count + 1, celp__err);
    CELP__PROPOGATE();

    str->items[str->count] = '\0';

    CELP__END();
}

CELP_DEF void 
celp__str_append(celp_str_t *str,
                 celp_ccharp c,
                 celp_err_t *err)
{
    CELP__INIT(err, str_append);

    celp__str_append_n(str, c, strlen(c), celp__err);
    CELP__PROPOGATE();

    CELP__END();
}

CELP_DEF celp_str_t 
celp__str_file(celp_ccharp path, celp_err_t *err)
{
    CELP__INIT_CLEAN(err, str_file, celp_str_t);

    celp_str_t str = {0};
    FILE *f = fopen(path, "rb");
    CELP__REQUIRE(f != NULL, CELP_ERR_FOPEN);

    CELP__REQUIRE_CLEAN(fseek(f, 0, SEEK_END) == 0, CELP_ERR_FSEEK);

    celp_i32 ft = ftell(f);
    CELP__REQUIRE_CLEAN(ft > 0, CELP_ERR_FTELL);
    celp_usize fsize = (celp_usize)ft;
    CELP__REQUIRE_CLEAN(fseek(f, 0, SEEK_SET) == 0, CELP_ERR_FSEEK);

    celp_str_init(&str);
    celp__da_reserve(&str, fsize + 1, celp__err);
    CELP__PROPOGATE_CLEAN();

    str.count = fread(str.items, 1, fsize, f);
    CELP__REQUIRE_CLEAN(str.count == fsize, CELP_ERR_FREAD);

    str.items[str.count] = '\0';

    fclose(f);
    f = NULL;

    celp__return_val = str;

    CELP__CLEAN {
        if (f != NULL) fclose(f);
        celp__da_free(&str, NULL);
    }

    CELP__FUNC_RETURN();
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
    celp_log(0, CELP_LOG_INFO_ARGS, "[STRV] ",
             "%.*s\n", (int)view.count, view.items);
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
    #define UNUSED                  CELP_UNUSED
    #define MAYBE_UNUSED            CELP_MAYBE_UNUSED
    #define COMP                    CELP_COMPARE 
    #define SWAP                    CELP_SWAP
    #define STRINGIFY               CELP_STRINGIFY
    #define STRINGIFY_CASE          CELP_STRINGIFY_CASE
    #define CAT                     CELP_CAT
    #define CATTT                   CELP_CATTT
    #define PREFIX                  CELP_PREFIX
    #define SUFFIX                  CELP_SUFFIX
    #define COUNT_OF                CELP_COUNT_OF
    #define MAKE_ENUM               CELP_MAKE_ENUM
    #define HASH                    CELP_HASH  
    #define MIN                     CELP_MIN
    #define MAX                     CELP_MAX
    #define CLAMP_MIN               CELP_CLAMP_MIN
    #define CLAMP_MAX               CELP_CLAMP_MAX
    #define CLAMP                   CELP_CLAMP
    //ERRORS
    #define OK                      CELP_OK
    #define NOK                     CELP_NOK
    #define err_to_str              celp_err_to_str
    //celp_log
    #define log                     celp_log
    #define log_buf                celp_log_buf
    #define LOG_INFO                CELP_LOG_INFO
    #define LOG_DEBUG               CELP_LOG_DEBUG
    #define LOG_ERROR               CELP_LOG_ERROR 
    #define LOG_TRACE               CELP_LOG_TRACE  
    #define INFO                    CELP_INFO 
    #define DEBUG                   CELP_DEBUG 
    #define ERROR                   CELP_ERROR 
    #define TRACE                   CELP_TRACE
    #define WARN                    CELP_WARN
    #define BREAK                   CELP_BREAK
    //CELP_STACK
    #define stack                   celp_stack
    #define stack_t                 celp_stack_t
    #define stack_fmt               celp_stack_fmt
    #define stack_arg               celp_stack_arg
    #define stack_print             celp_stack_print
    #define stack_init              celp_stack_init
    #define stack_push              celp_stack_push
    #define stack_pop               celp_stack_pop
    //CELP_DA
    #define da                      celp_da
    #define da_t                    celp_da_t
    #define da_fmt                  celp_da_fmt
    #define da_arg                  celp_da_arg
    #define da_print                celp_da_print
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
    #define ll_fmt                  celp_ll_fmt
    #define ll_arg                  celp_ll_arg
    #define ll_print                celp_ll_print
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
    #define ll_foreach              celp_ll_foreach
    #define ll_free                 celp_ll_free
    //celp_links
    #define link_t                  celp_link_t
    #define link_part_of            celp_link_part_of
    #define links_t                 celp_links_t
    #define links_init              celp_links_init
    #define links_add               celp_links_add
    #define links_unlink            celp_links_unlink
    #define links_foreach           celp_links_foreach
    //celp_map
    #define kv                      celp_kv
    #define kv_t                    celp_kv_t
    #define map                     celp_map
    #define map_t                   celp_map_t 
    #define map_fmt                 celp_map_fmt
    #define map_arg                 celp_map_arg
    #define map_print               celp_map_print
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
    #define m4_rotx                 celp_m4_rotx
    #define m4_roty                 celp_m4_roty
    #define m4_rotz                 celp_m4_rotz 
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
