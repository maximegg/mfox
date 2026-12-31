#define _GNU_SOURCE /* realpath, access, posix_spawnp, mkdtemp, stat; pipe2, accept4, SOCK_CLOEXEC */
#include "mfox_rt.h"
#include "mfox_float.h"
#include "mfox_case.h"

#include <errno.h>
#include <math.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>
#include <unistd.h>
#include <spawn.h>
#include <sys/wait.h>
#include <sys/stat.h>
#include <dirent.h>
#include <time.h>
#include <sys/random.h>
#include <signal.h>
#include <sys/prctl.h>
#include <sys/resource.h>
#include <pthread.h>
#include <stdatomic.h>
#include <sys/socket.h>
#include <netdb.h>
#include <poll.h>
#include <fcntl.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <termios.h>
#include <sys/ioctl.h>
#include <sys/syscall.h>

extern char **environ;

/* The state of one thread (§13.5): its objects and cycle detector, its stack, its buffers, its random
   generator. Each thread has its own; the objects never go from one thread to another, except as a
   copy sent (§13.5). */
#define TLS _Thread_local

/* ---------- Panics ---------- */

/* A panic stops the program at once (§11.4): the objects still alive are not released, and the
   handlers of exit (atexit, the leak check of the sanitizers) do not run. */
static void term_restore(void);

static _Noreturn void stop(void) {
    term_restore();                 /* a panic during term.read_key: the terminal as it was */
    fflush(NULL);
    _Exit(MFOX_PANIC_CODE);
}

/* A panic in a thread stops the whole program (§13.5), its message followed by the place where the
   thread was started. Two panics at once: the first one is printed, the second waits for the end. */
static pthread_mutex_t panic_lock = PTHREAD_MUTEX_INITIALIZER;
typedef struct {
    const char *file;               /* NULL: no place (the main thread) */
    int64_t line, column;
} Place;
static TLS Place started_at;        /* where this thread was started; file NULL in the main thread */

/* mfox test (§16.5): in the process of one test, its name and place; name NULL elsewhere. A panic
   there is the failure of the test, written as such (test_failure, below). */
static struct { const char *name, *file; int64_t line; } test_child;
static bool test_json;              /* mfox test --json: the results as JSON Lines */
static void test_failure(const char *name, const char *file, int64_t line, const char *what, const char *message, size_t len);

static void panic_begin(void) {
    pthread_mutex_lock(&panic_lock);    /* never unlocked: the program stops */
    fflush(stdout);
}

static _Noreturn void panic_end(void) {
    if (started_at.file)
        fprintf(stderr, " (in the thread started at %s:%lld:%lld)", started_at.file, (long long)started_at.line,
                (long long)started_at.column);
    fputc('\n', stderr);
    stop();
}

_Noreturn void mfox_panic(const char *file, int64_t line, int64_t column, const char *message) {
    panic_begin();
    if (test_child.name) {
        char text[1024];
        int n = snprintf(text, sizeof text, "%s", message);
        if (started_at.file && n >= 0 && (size_t)n < sizeof text)
            snprintf(text + n, sizeof text - (size_t)n, " (in the thread started at %s:%lld:%lld)", started_at.file,
                     (long long)started_at.line, (long long)started_at.column);
        test_failure(test_child.name, file ? file : test_child.file, file ? line : test_child.line, "panic: ", text, strlen(text));
        stop();
    }
    if (file) fprintf(stderr, "%s:%lld:%lld: ", file, (long long)line, (long long)column);
    fprintf(stderr, "panic: %s", message);
    panic_end();
}

_Noreturn void mfox_panic_index(const char *file, int64_t line, int64_t column, int64_t index_expr, int64_t size) {
    char message[96];
    snprintf(message, sizeof message, "index %lld out of bounds (length %lld)", (long long)index_expr, (long long)size);
    mfox_panic(file, line, column, message);
}

/* An array or a dictionary converted into an Iterable (§6.4, §9.8): its length changed while an
   iterator of the prelude went through it. The place is where it became an Iterable. */
_Noreturn void mfox_panic_loop(const char *file, int64_t line, int64_t column, bool dict) {
    mfox_panic(file, line, column, dict ? "the dictionary was modified during the loop (its length changed)"
                                        : "the array was modified during the loop (its length changed)");
}

/* math.floor, math.ceil, math.round (§13.2): x, a number, does not fit in an int. */
_Noreturn void mfox_panic_float_to_int(const char *file, int64_t line, int64_t column, const char *name, double x) {
    char text[MFOX_FLOAT_TEXT];
    char message[MFOX_FLOAT_TEXT + 64];
    text[mfox_format_float(x, text)] = 0;
    snprintf(message, sizeof message, "math.%s: %s does not fit in an int", name, text);
    mfox_panic(file, line, column, message);
}

/* math.clamp(x, low, high) (§13.2): bounds in the wrong order, or a NaN bound. */
_Noreturn void mfox_panic_clamp_int(const char *file, int64_t line, int64_t column, int64_t low, int64_t high) {
    char message[96];
    snprintf(message, sizeof message, "math.clamp: low (%lld) is greater than high (%lld)", (long long)low, (long long)high);
    mfox_panic(file, line, column, message);
}

_Noreturn void mfox_panic_clamp_float(const char *file, int64_t line, int64_t column, double low, double high) {
    if (low != low) mfox_panic(file, line, column, "math.clamp: low is NaN");
    if (high != high) mfox_panic(file, line, column, "math.clamp: high is NaN");
    char a[MFOX_FLOAT_TEXT], b[MFOX_FLOAT_TEXT];
    char message[2 * MFOX_FLOAT_TEXT + 64];
    a[mfox_format_float(low, a)] = 0;
    b[mfox_format_float(high, b)] = 0;
    snprintf(message, sizeof message, "math.clamp: low (%s) is greater than high (%s)", a, b);
    mfox_panic(file, line, column, message);
}

static _Noreturn void out_of_memory(void) {
    panic_begin();
    if (test_child.name) {
        test_failure(test_child.name, test_child.file, test_child.line, "panic: ", "out of memory", 13);
        stop();
    }
    fprintf(stderr, "panic: out of memory");
    panic_end();
}

/* ---------- Memory ---------- */

/* The counter (A.2): the count in the low 48 bits; above, the state of the cycle detector. -1
   (immortal) has all these bits at 1: it is always tested first, before any masking. */
#define RC_COUNT ((INT64_C(1) << 48) - 1)
#define RC_BUFFERED (INT64_C(1) << 48)        /* in the candidate list (or in the garbage of a pass) */
#define RC_COLOR (INT64_C(3) << 49)
#define RC_BLACK INT64_C(0)                   /* in use, or not examined */
#define RC_GRAY (INT64_C(1) << 49)            /* its internal references are being subtracted */
#define RC_WHITE (INT64_C(2) << 49)           /* held only from inside the examined subgraph */
#define RC_ACYCLIC (INT64_C(1) << 51)         /* never on a cycle: never a candidate, never visited */

static TLS int64_t live_objects;            /* allocated and not yet freed by this thread (§15.3) */
static TLS int64_t freeing;                     /* depth of free_contents being run */
static TLS int64_t roots_len;
static TLS int64_t threshold = 10000;         /* START_THRESHOLD, below */
static bool collect_always;
static int64_t collect_every;                 /* MFOX_COLLECT_EVERY=N: a pass every N candidates (0: no) */
static TLS int64_t since_pass;                   /* candidates since the last pass */
static TLS bool collect_pending;
static void add_candidate(MfoxHeader *o);
static void collect(void);

/* An object whose kind has no references that may lead back to it is marked RC_ACYCLIC from the
   start: a str, an array without references, an object whose class has no refs (the compiler
   leaves them out for the classes that are never on a cycle, cycles.mfox). Arrays and dictionaries
   with references get it from their constructor (mfox_array_new_acyclic, mfox_dict_new_acyclic),
   or from the array they are copied from. */
void *mfox_alloc(int64_t size, const MfoxClass *cls) {
    MfoxHeader *o = calloc(1, (size_t)size);
    if (!o) out_of_memory();
    bool may_cycle = cls && (cls == &mfox_class_array_refs || cls == &mfox_class_dict || (cls->refs && cls->refs[0] > 0));
    o->counter = may_cycle ? 1 : 1 | RC_ACYCLIC;
    o->cls = cls;
    live_objects++;
    return o;
}

/* Counters of retain, release and candidates, for measurements only: compiled in with
   -DMFOX_COUNT, printed on stderr at exit (not after a panic). */
#ifdef MFOX_COUNT
static int64_t count_retain, count_release, count_candidates;
static void print_counts(void) {
    fprintf(stderr, "retain %lld release %lld candidates %lld\n", (long long)count_retain,
            (long long)count_release, (long long)count_candidates);
}
#define COUNT(x) ((x)++)
#else
#define COUNT(x) ((void)0)
#endif

void mfox_retain(void *object) {
    COUNT(count_retain);
    MfoxHeader *o = object;
    if (o && o->counter > 0) o->counter++;    /* immortal: negative */
}

/* A counter that goes down without reaching 0 makes the object a candidate (§15.2): it may be the
   last outside reference to a cycle. One that reaches 0 frees the contents; the block of a
   candidate is only freed by the next pass, so that the list never holds a dangling pointer. A pass
   never starts inside free_contents: an object half freed is never examined.
   Without recursion (like the "trashcan" of CPython): an object whose count reaches 0 while
   free_contents runs is put on the stack of the dying objects, and the outermost release frees
   them one by one in a loop. Releasing a list of a million cells thus takes no C stack. The stack
   is linked through the counters of its objects, which nobody reads any more (count 0), bit 0
   telling a candidate (RC_BUFFERED): no allocation. */
static TLS MfoxHeader *dying;

static void release_last(MfoxHeader *o, int64_t c) {
    o->counter = (int64_t)(uintptr_t)dying | ((c & RC_BUFFERED) ? 1 : 0);      /* blocks: 16-aligned */
    dying = o;
    if (freeing) return;                  /* freed by the loop of the outermost release */
    freeing++;
    while ((o = dying)) {
        int64_t link = o->counter;
        dying = (MfoxHeader *)(uintptr_t)(link & ~INT64_C(1));
        if (o->cls && o->cls->free_contents) o->cls->free_contents(o);      /* may stack others */
        live_objects--;
        if (link & 1) o->counter = RC_BUFFERED;         /* count 0: the next pass frees the block */
        else free(o);
    }
    freeing--;
    if (collect_pending) collect();
}

void mfox_release(void *object) {
    COUNT(count_release);
    MfoxHeader *o = object;
    if (!o || o->counter <= 0) return;        /* NULL, immortal: before any masking */
    int64_t c = --o->counter;
    if ((c & RC_COUNT) == 0) release_last(o, c);
    else if (!(c & (RC_BUFFERED | RC_ACYCLIC))) add_candidate(o);
}

/* The objects of the threads that ended, still alive or freed since by another thread (a message
   or a result is allocated by one thread and freed by another): the sum stays exact. */
static _Atomic int64_t exited_live;

int64_t mfox_live_objects(void) { return live_objects + atomic_load(&exited_live); }

bool mfox_is_instance(const void *object, const MfoxClass *cls) {
    if (!object) return false;
    for (const MfoxClass *c = ((const MfoxHeader *)object)->cls; c; c = c->parent)
        if (c == cls) return true;
    return false;
}

void *const *mfox_find_itable(const void *object, const void *id) {
    if (!object) return NULL;
    const MfoxInterfaces *list = ((const MfoxHeader *)object)->cls->interfaces;
    if (!list) return NULL;
    for (int64_t k = 0; k < list->count; k++)
        if (list->impls[k].id == id) return list->impls[k].itable;
    return NULL;
}

/* ---------- Errors ---------- */

static const MfoxStr *error_message(const void *error) {
    return *(MfoxStr *const *)((const char *)error + sizeof(MfoxHeader));
}

/* "what (Class): message" at the place given. */
static _Noreturn void panic_error(const char *file, int64_t line, int64_t column, const void *error, const char *what) {
    const MfoxStr *m = error_message(error);
    const char *cls = ((const MfoxHeader *)error)->cls->name;
    size_t n = strlen(what) + strlen(cls) + (size_t)m->len + 8;
    char *message = malloc(n);
    if (!message) out_of_memory();
    int k = snprintf(message, n, "%s (%s): ", what, cls);
    memcpy(message + k, m->bytes, (size_t)m->len + 1); /* a NUL byte in the message ends it here */
    mfox_panic(file, line, column, message);
}

/* The error that a 'try' is returning to the caller, while the function releases its locals
   (§11.2): a Thread freed then, whose own error was never read, names it in its panic, so that it
   is not lost. Set by the compiled code just before those releases, cleared just after. */
static TLS struct { const char *file; int64_t line; const void *error; } returning;

void mfox_returning_error(const char *file, int64_t line, int64_t column, const void *error) {
    (void)column;
    returning.file = file;
    returning.line = line;
    returning.error = error;
}

_Noreturn void mfox_panic_ignored_error(const char *file, int64_t line, int64_t column, const void *error) {
    panic_error(file, line, column, error, "ignored error");
}

/* x catch panic (§11.2): the call that was said not to fail did fail. */
_Noreturn void mfox_panic_caught_error(const char *file, int64_t line, int64_t column, const void *error) {
    panic_error(file, line, column, error, "unexpected error, caught by 'catch panic'");
}

void mfox_main_error(const void *error) {
    const MfoxStr *m = error_message(error);
    fflush(stdout);
    fprintf(stderr, "unhandled error (%s): ", ((const MfoxHeader *)error)->cls->name);
    fwrite(m->bytes, 1, (size_t)m->len, stderr); /* as it is, NUL bytes included */
    fputc('\n', stderr);
    mfox_release((void *)error);
}

/* ---------- str ---------- */

const MfoxClass mfox_class_str = {"str", NULL, NULL, NULL, NULL};

static MfoxStr *str_new(int64_t len) {
    MfoxStr *s = mfox_alloc((int64_t)sizeof(MfoxStr) + len + 1, &mfox_class_str);
    s->len = len;
    return s;
}

static MfoxStr *str_from(const char *bytes, int64_t len) {
    MfoxStr *s = str_new(len);
    memcpy(s->bytes, bytes, (size_t)len);
    return s;
}

MfoxStr *mfox_str_concat(const MfoxStr *a, const MfoxStr *b) {
    if (a->len > INT64_MAX - (int64_t)sizeof(MfoxStr) - 1 - b->len) out_of_memory();
    MfoxStr *s = str_new(a->len + b->len);
    memcpy(s->bytes, a->bytes, (size_t)a->len);
    memcpy(s->bytes + a->len, b->bytes, (size_t)b->len);
    return s;
}

bool mfox_str_equal(const MfoxStr *a, const MfoxStr *b) {
    return a == b || (a->len == b->len && memcmp(a->bytes, b->bytes, (size_t)a->len) == 0);
}

int32_t mfox_str_compare(const MfoxStr *a, const MfoxStr *b) {
    int64_t n = a->len < b->len ? a->len : b->len;
    int c = n ? memcmp(a->bytes, b->bytes, (size_t)n) : 0;
    if (c != 0) return c < 0 ? -1 : 1;
    return a->len < b->len ? -1 : a->len > b->len ? 1 : 0;
}

MfoxStr *mfox_str_int(int64_t n) {
    char buffer[32];
    int k = snprintf(buffer, sizeof buffer, "%lld", (long long)n);
    return str_from(buffer, k);
}

MfoxStr *mfox_str_float(double d) {
    char buffer[MFOX_FLOAT_TEXT];
    return str_from(buffer, mfox_format_float(d, buffer));
}

MfoxStr *mfox_str_f32(float f) {
    char buffer[MFOX_FLOAT_TEXT];
    return str_from(buffer, mfox_format_f32(f, buffer));
}

/* The float whose shortest text is that of the f32 f: f"{x:>8}" formats it as a float (§7.7). */
double mfox_f32_shown(float f) {
    if (isnan(f) || isinf(f)) return (double)f;
    char buffer[MFOX_FLOAT_TEXT];
    mfox_format_f32(f, buffer);
    return strtod(buffer, NULL);
}

MfoxStr *mfox_str_bool(bool b) { return b ? str_from("true", 4) : str_from("false", 5); }

/* The character c encoded in UTF-8 into o (the compiler guarantees a valid Unicode character): its
   number of bytes. */
static int utf8_encode(int32_t c, char o[4]) {
    uint32_t u = (uint32_t)c;
    if (u < 0x80) { o[0] = (char)u; return 1; }
    if (u < 0x800) { o[0] = (char)(0xC0 | (u >> 6)); o[1] = (char)(0x80 | (u & 0x3F)); return 2; }
    if (u < 0x10000) {
        o[0] = (char)(0xE0 | (u >> 12)); o[1] = (char)(0x80 | ((u >> 6) & 0x3F)); o[2] = (char)(0x80 | (u & 0x3F));
        return 3;
    }
    o[0] = (char)(0xF0 | (u >> 18)); o[1] = (char)(0x80 | ((u >> 12) & 0x3F));
    o[2] = (char)(0x80 | ((u >> 6) & 0x3F)); o[3] = (char)(0x80 | (u & 0x3F));
    return 4;
}

MfoxStr *mfox_str_char(int32_t c) {
    char o[4];
    return str_from(o, utf8_encode(c, o));
}

MfoxStr *mfox_str_from_cstr(const char *s) { return s ? str_from(s, (int64_t)strlen(s)) : str_from("", 0); }
MfoxStr *mfox_str_from_cstr_or_null(const char *s) { return s ? str_from(s, (int64_t)strlen(s)) : NULL; }

/* ---------- StrBuilder (§4.2) ---------- */

/* A buffer that doubles its capacity when full. It holds no reference: acyclic (§15.2). */
static void builder_free(void *object) { free(((MfoxStrBuilder *)object)->bytes); }

const MfoxClass mfox_class_builder = {"StrBuilder", builder_free, NULL, NULL, NULL};

MfoxStrBuilder *mfox_builder_new(int64_t capacity, const char *file, int64_t line, int64_t column) {
    if (capacity < 0) {
        char message[96];
        snprintf(message, sizeof message, "StrBuilder.with_capacity(%lld): the capacity is negative", (long long)capacity);
        mfox_panic(file, line, column, message);
    }
    MfoxStrBuilder *b = mfox_alloc((int64_t)sizeof(MfoxStrBuilder), &mfox_class_builder);
    if (capacity > 0) {
        b->bytes = malloc((size_t)capacity);
        if (!b->bytes) out_of_memory();
        b->cap = capacity;
    }
    return b;
}

/* Appends n bytes at p. p may point into the buffer itself (b.add(b)): when the buffer grows, the
   new one is filled from p before the old one is freed. */
static const MfoxClass fstring_buffer = {"f-string buffer", NULL, NULL, NULL, NULL};
#define STR_HEAD ((int64_t)offsetof(MfoxStr, bytes))

static void builder_append(MfoxStrBuilder *b, const char *p, int64_t n) {
    if (n <= b->cap - b->len) {
        if (n > 0) memcpy(b->bytes + b->len, p, (size_t)n);      /* never overlaps: after len */
        b->len += n;
        return;
    }
    if (n > INT64_MAX / 2 - b->len) out_of_memory();
    int64_t cap = b->cap > 0 ? b->cap : 16;
    while (cap < b->len + n) cap *= 2;
    if (b->header.cls == &fstring_buffer) {
        /* the hidden buffer of an f"…": its block keeps the room of a str header in front, and
           grows in place if it can (p never points into it) */
        char *block = realloc(b->bytes - STR_HEAD, (size_t)(STR_HEAD + cap + 1));
        if (!block) out_of_memory();
        b->bytes = block + STR_HEAD;
        b->cap = cap;
        memcpy(b->bytes + b->len, p, (size_t)n);
        b->len += n;
        return;
    }
    char *bytes = malloc((size_t)cap);
    if (!bytes) out_of_memory();
    if (b->len > 0) memcpy(bytes, b->bytes, (size_t)b->len);
    memcpy(bytes + b->len, p, (size_t)n);
    free(b->bytes);
    b->bytes = bytes;
    b->cap = cap;
    b->len += n;
}

/* A builder on the stack, for a str made by the runtime: its bytes are freed by the caller. */
static MfoxStrBuilder local_builder(int64_t capacity) {
    MfoxStrBuilder b;
    memset(&b, 0, sizeof b);
    if (capacity > 0) {
        b.bytes = malloc((size_t)capacity);
        if (!b.bytes) out_of_memory();
        b.cap = capacity;
    }
    return b;
}

void mfox_builder_add_str(MfoxStrBuilder *b, const MfoxStr *s) { builder_append(b, s->bytes, s->len); }
void mfox_builder_add_builder(MfoxStrBuilder *b, const MfoxStrBuilder *o) { builder_append(b, o->bytes, o->len); }

void mfox_builder_add_int(MfoxStrBuilder *b, int64_t n) {
    char buffer[32];
    builder_append(b, buffer, snprintf(buffer, sizeof buffer, "%lld", (long long)n));
}

void mfox_builder_add_float(MfoxStrBuilder *b, double d) {
    char buffer[MFOX_FLOAT_TEXT];
    builder_append(b, buffer, mfox_format_float(d, buffer));
}

void mfox_builder_add_f32(MfoxStrBuilder *b, float f) {
    char buffer[MFOX_FLOAT_TEXT];
    builder_append(b, buffer, mfox_format_f32(f, buffer));
}

void mfox_builder_add_bool(MfoxStrBuilder *b, bool v) { v ? builder_append(b, "true", 4) : builder_append(b, "false", 5); }

void mfox_builder_add_char(MfoxStrBuilder *b, int32_t c) {
    char o[4];
    builder_append(b, o, utf8_encode(c, o));
}

void mfox_builder_clear(MfoxStrBuilder *b) { b->len = 0; }

/* ---------- f"…" (§7.7): a hidden buffer on the stack of the caller, whose block has the shape of a
   str (room for its header in front): at the end the block becomes the str, without a copy. */

void mfox_fstring_begin(MfoxStrBuilder *b, int64_t capacity) {
    memset(b, 0, sizeof *b);
    b->header.cls = &fstring_buffer;
    if (capacity < 16) capacity = 16;
    char *block = malloc((size_t)(STR_HEAD + capacity + 1));
    if (!block) out_of_memory();
    b->bytes = block + STR_HEAD;
    b->cap = capacity;
}

MfoxStr *mfox_fstring_end(MfoxStrBuilder *b) {
    char *block = b->bytes - STR_HEAD;
    if (b->cap > b->len + 64) {        /* give back a large unused end */
        char *smaller = realloc(block, (size_t)(STR_HEAD + b->len + 1));
        if (smaller) block = smaller;
    }
    MfoxStr *s = (MfoxStr *)block;
    s->header.counter = 1 | RC_ACYCLIC;          /* as mfox_alloc gives it */
    s->header.cls = &mfox_class_str;
    live_objects++;
    s->len = b->len;
    s->bytes[b->len] = 0;
    return s;
}

/* Appends k copies of c. */
static void add_repeated(MfoxStrBuilder *b, char c, int64_t k) {
    char chunk[64];
    memset(chunk, c, sizeof chunk);
    while (k > 0) {
        int64_t n = k < (int64_t)sizeof chunk ? k : (int64_t)sizeof chunk;
        builder_append(b, chunk, n);
        k -= n;
    }
}

/* The number of characters of UTF-8 text: the bytes that do not continue a character. */
static int64_t char_count(const char *p, int64_t n) {
    int64_t k = 0;
    for (int64_t i = 0; i < n; i++) k += ((unsigned char)p[i] & 0xC0) != 0x80;
    return k;
}

/* text (n bytes) padded to width characters (§7.7). align: 0 the default (numbers to the right,
   text to the left), 1 '<', 2 '>', 3 '^' (the extra space on the right). zero: zeros after the
   sign instead of spaces in front. */
static void add_padded(MfoxStrBuilder *b, const char *text, int64_t n, int align, int64_t width, bool number, bool zero) {
    int64_t chars = char_count(text, n);
    int64_t pad = width > chars ? width - chars : 0;
    if (pad == 0) {
        builder_append(b, text, n);
        return;
    }
    if (zero) {
        int64_t sign = n > 0 && (text[0] == '-' || text[0] == '+');
        builder_append(b, text, sign);
        add_repeated(b, '0', pad);
        builder_append(b, text + sign, n - sign);
        return;
    }
    if (align == 0) align = number ? 2 : 1;
    int64_t left = align == 1 ? 0 : align == 2 ? pad : pad / 2;
    add_repeated(b, ' ', left);
    builder_append(b, text, n);
    add_repeated(b, ' ', pad - left);
}

/* {n:format} for an int (§7.7): type 0 (decimal), 'x', 'X' or 'b'; a negative number keeps its
   sign (-2a), it is not written in two's complement. */
void mfox_builder_format_int(MfoxStrBuilder *b, int64_t n, int32_t align, bool plus, bool zero, int64_t width, int32_t type) {
    char text[80];
    int k = 0;
    if (n < 0) text[k++] = '-';
    else if (plus) text[k++] = '+';
    uint64_t m = n < 0 ? (uint64_t)0 - (uint64_t)n : (uint64_t)n;
    unsigned base = type == 'x' || type == 'X' ? 16 : type == 'b' ? 2 : 10;
    const char *figures = type == 'X' ? "0123456789ABCDEF" : "0123456789abcdef";
    char reversed[70];
    int r = 0;
    do {
        reversed[r++] = figures[m % base];
        m /= base;
    } while (m > 0);
    while (r > 0) text[k++] = reversed[--r];
    add_padded(b, text, k, align, width, true, zero);
}

/* Digits d[0..count) (a value d0.d1d2… x 10^exponent) rounded to keep digits, halves away from
   zero: digits of the text, as by hand (§7.7). The result goes to out (room for keep + 1 digits),
   possibly one digit longer after a carry (9.995 -> 10.00): returns 1 then, otherwise 0. keep may be
   0 or less: the result is then 0, or 1 if the first dropped digit is at least 5. */
static int round_digits(const char *d, int count, int64_t keep, char *out) {
    if (keep < 0) {
        out[0] = '0';
        return 0;
    }
    for (int64_t i = 0; i < keep; i++) out[i] = i < count ? d[i] : '0';
    bool up = keep < count && d[keep] >= '5';
    if (!up) return 0;
    int64_t i = keep - 1;
    while (i >= 0 && out[i] == '9') out[i--] = '0';
    if (i >= 0) {
        out[i]++;
        return 0;
    }
    memmove(out + 1, out, (size_t)keep);
    out[0] = '1';
    return 1;
}

/* {x:format} for a float (§7.7): precision -1 (none) or a number of decimals; type 0 or 'e'.
   The rounding is done on the digits of str(x), halves away from zero: f"{2.675:.2}" is 2.68. */
void mfox_builder_format_float(MfoxStrBuilder *b, double x, int32_t align, bool plus, bool zero, int64_t width,
                               int64_t precision, int32_t type) {
    if (isnan(x) || isinf(x)) {
        const char *t = isnan(x) ? "nan" : x > 0 ? "inf" : "-inf";
        char text[8];
        int k = 0;
        if (plus && t[0] != '-') text[k++] = '+';
        k += snprintf(text + k, sizeof text - (size_t)k, "%s", t);
        add_padded(b, text, k, align, width, true, false);
        return;
    }
    char d[24];
    int exponent, negative;
    int count = mfox_float_digits(x, d, &exponent, &negative);
    if (x == 0.0) exponent = 0;
    /* room: sign, the digits before the point (up to 309), the point, the decimals, the exponent */
    int64_t room = 16 + (exponent > 0 ? exponent : 0) + (precision > 0 ? precision : 0) + 24 + (exponent < 0 ? -exponent : 0);
    char *text = malloc((size_t)room);
    char *digits = malloc((size_t)room);
    if (!text || !digits) out_of_memory();
    int64_t k = 0;
    if (negative) text[k++] = '-';
    else if (plus) text[k++] = '+';
    if (type == 'e') {
        int64_t keep = precision < 0 ? count : precision + 1;
        int carry = round_digits(d, count, keep, digits);
        int64_t e = exponent + carry;
        text[k++] = digits[0];
        if (keep > 1) {
            text[k++] = '.';
            for (int64_t i = 1; i < keep; i++) text[k++] = digits[i];
        }
        k += snprintf(text + k, (size_t)(room - k), "e%c%02d", e < 0 ? '-' : '+', (int)(e < 0 ? -e : e));
    } else if (precision < 0) {
        char t[MFOX_FLOAT_TEXT];
        int n = mfox_format_float(x, t);
        int skip = t[0] == '-';
        memcpy(text + k, t + skip, (size_t)(n - skip));
        k += n - skip;
    } else {
        /* the digits of x * 10^precision, rounded: keep = digits before the point + decimals */
        int64_t keep = exponent + 1 + precision;
        int64_t n;
        if (keep <= 0) {
            n = 1;
            digits[0] = keep == 0 && d[0] >= '5' ? '1' : '0';
        } else {
            n = keep + round_digits(d, count, keep, digits);
        }
        /* at least one digit before the point */
        int64_t before = n - precision;
        if (before <= 0) {
            text[k++] = '0';
            if (precision > 0) text[k++] = '.';
            for (int64_t i = before; i < 0; i++) text[k++] = '0';
            for (int64_t i = 0; i < n; i++) text[k++] = digits[i];
        } else {
            for (int64_t i = 0; i < before; i++) text[k++] = digits[i];
            if (precision > 0) {
                text[k++] = '.';
                for (int64_t i = before; i < n; i++) text[k++] = digits[i];
            }
        }
    }
    add_padded(b, text, k, align, width, true, zero);
    free(digits);
    free(text);
}

/* {s:format} for a str (and the text of any other Printable): width and alignment only. */
void mfox_builder_format_str(MfoxStrBuilder *b, const MfoxStr *s, int32_t align, int64_t width) {
    add_padded(b, s->bytes, s->len, align, width, false, false);
}

MfoxStr *mfox_builder_str(const MfoxStrBuilder *b) { return b->len > 0 ? str_from(b->bytes, b->len) : str_from("", 0); }

/* ---------- T[] ---------- */

/* A single reference, at the start of the cell (str, array, dictionary, object, their T?). */
static MfoxRefs one_ref[] = {1, 0};

static void cell_retain(MfoxRefs *refs, char *cell) {
    if (refs)
        for (int64_t k = 1; k <= refs[0]; k++) mfox_retain(*(void **)(cell + refs[k]));
}

/* Releases the references of a cell and clears them (releasing may reach the cell again). */
static void cell_release(MfoxRefs *refs, char *cell) {
    if (refs)
        for (int64_t k = 1; k <= refs[0]; k++) {
            void **p = (void **)(cell + refs[k]);
            void *v = *p;
            *p = NULL;
            mfox_release(v);
        }
}

static void array_free(void *object) {
    MfoxArray *t = object;
    free(t->cells);
}

/* Array whose cells hold references: they are released before freeing. */
static void array_refs_free(void *object) {
    MfoxArray *t = object;
    for (int64_t i = 0; i < t->len; i++) cell_release(t->refs, t->cells + i * t->cell_size);
    free(t->cells);
}

const MfoxClass mfox_class_array = {"array", array_free, NULL, NULL, NULL};
const MfoxClass mfox_class_array_refs = {"array", array_refs_free, NULL, NULL, NULL};

static void array_grow(MfoxArray *t, int64_t capacity) {
    if (capacity <= t->cap) return;
    if (capacity > INT64_MAX / 2 / t->cell_size) out_of_memory();
    char *c = realloc(t->cells, (size_t)(capacity * t->cell_size));
    if (!c) out_of_memory();
    memset(c + t->cap * t->cell_size, 0, (size_t)((capacity - t->cap) * t->cell_size));
    t->cells = c;
    t->cap = capacity;
}

MfoxArray *mfox_array_new_refs(int64_t cell_size, MfoxRefs *refs, int64_t capacity) {
    MfoxArray *t = mfox_alloc(sizeof(MfoxArray), refs ? &mfox_class_array_refs : &mfox_class_array);
    t->cell_size = cell_size;
    t->refs = refs;
    array_grow(t, capacity);
    return t;
}

MfoxArray *mfox_array_new_acyclic(int64_t cell_size, MfoxRefs *refs, int64_t capacity) {
    MfoxArray *t = mfox_array_new_refs(cell_size, refs, capacity);
    t->header.counter |= RC_ACYCLIC;
    return t;
}

/* A new array of the same kind as t (a copy of some of its cells): never on a cycle if t is not. */
static MfoxArray *array_like(const MfoxArray *t, int64_t capacity) {
    MfoxArray *r = mfox_array_new_refs(t->cell_size, t->refs, capacity);
    r->header.counter |= t->header.counter & RC_ACYCLIC;
    return r;
}

MfoxArray *mfox_array_new(int64_t cell_size, int32_t counted_cells, int64_t capacity) {
    return mfox_array_new_refs(cell_size, counted_cells ? one_ref : NULL, capacity);
}

/* 1 when this runtime runs on x86-64 Linux: the compiler passes tuples to C there only (§14). */
int32_t mfox_c_abi_sysv(void) {
#if defined(__x86_64__) && defined(__linux__)
    return 1;
#else
    return 0;
#endif
}

/* The n cells of a T[n] seen as a T[] (§4.10): a header in the caller's memory, immortal (never
   retained nor freed), over cells that it does not own. */
void mfox_fixed_view(MfoxArray *view, void *cells, int64_t n, int64_t cell_size, int32_t counted_cells, MfoxRefs *refs) {
    view->header.counter = -1;
    view->header.cls = &mfox_class_array;
    view->len = n;
    view->cap = n;
    view->cells = cells;
    view->cell_size = cell_size;
    view->refs = refs ? refs : counted_cells ? one_ref : NULL;
    if (view->refs) view->header.cls = &mfox_class_array_refs;
}

/* The n cells at `cells` copied into t, empty with room for them: their references move into t. */
void mfox_array_fill(MfoxArray *t, const void *cells, int64_t n) {
    memcpy(t->cells, cells, (size_t)(n * t->cell_size));
    t->len = n;
}

/* The bounds of t[a..b], t[a..] and t[..b] (§7.6): open says which bound was not written (0 both
   written, 1 the end left out, 2 the start left out), so that the message names the bound written. */
static void check_slice(int64_t a, int64_t b, int64_t len, int64_t open, const char *file, int64_t line, int64_t column) {
    if (a >= 0 && b <= len && a <= b) return;
    char message[160];
    if (open == 1)
        snprintf(message, sizeof message, "slice [%lld..]: %lld is out of bounds (length %lld)", (long long)a, (long long)a,
                 (long long)len);
    else if (open == 2)
        snprintf(message, sizeof message, "slice [..%lld]: %lld is out of bounds (length %lld)", (long long)b, (long long)b,
                 (long long)len);
    else if (a >= 0 && b <= len)
        snprintf(message, sizeof message, "slice [%lld..%lld]: the start is after the end", (long long)a, (long long)b);
    else
        snprintf(message, sizeof message, "slice [%lld..%lld] out of bounds (length %lld)", (long long)a, (long long)b,
                 (long long)len);
    mfox_panic(file, line, column, message);
}

/* t[a..b]: a copy of the cells a (included) to b (excluded), with the bounds of s[a..b] (§7.6). */
MfoxArray *mfox_array_slice(const MfoxArray *t, int64_t a, int64_t b, int64_t open, const char *file, int64_t line, int64_t column) {
    check_slice(a, b, t->len, open, file, line, column);
    MfoxArray *r = array_like(t, b - a);
    if (b > a) memcpy(r->cells, t->cells + a * t->cell_size, (size_t)((b - a) * t->cell_size));
    r->len = b - a;
    for (int64_t i = 0; i < r->len; i++) cell_retain(r->refs, r->cells + i * r->cell_size);
    return r;
}

/* array.generate(n, f): room for n cells, so that pushing them does not move the array. */
void mfox_array_reserve(MfoxArray *t, int64_t n) {
    if (n > t->cap) array_grow(t, n);
}

/* t + u: a new array, the cells of t then those of u (retained). */
MfoxArray *mfox_array_concat(const MfoxArray *t, const MfoxArray *u) {
    MfoxArray *r = array_like(t, t->len + u->len);
    if (t->len > 0) memcpy(r->cells, t->cells, (size_t)(t->len * t->cell_size));
    if (u->len > 0) memcpy(r->cells + t->len * t->cell_size, u->cells, (size_t)(u->len * u->cell_size));
    r->len = t->len + u->len;
    for (int64_t i = 0; i < r->len; i++) cell_retain(r->refs, r->cells + i * r->cell_size);
    return r;
}

/* t.extend(u): the cells of u (retained) added at the end of t; t.extend(t) doubles t. */
void mfox_array_extend(MfoxArray *t, const MfoxArray *u) {
    int64_t n = u->len;
    if (n == 0) return;
    if (t->len + n > t->cap) {
        int64_t cap = t->cap < 4 ? 4 : t->cap * 2;
        if (cap < t->len + n) cap = t->len + n;
        array_grow(t, cap);
    }
    char *dst = t->cells + t->len * t->cell_size;
    memcpy(dst, u->cells, (size_t)(n * t->cell_size));     /* u == t: its cells were moved by array_grow, still valid */
    for (int64_t i = 0; i < n; i++) cell_retain(t->refs, dst + i * t->cell_size);
    t->len += n;
}

/* t.find(x), t.contains(x) (§4.2): the position of the first cell equal to the value at x, or -1.
   equal(cell, x) compares with ==; NULL: the cells are compared byte for byte (int, char, bool,
   byte, the enumerations). t is read again at each turn: an __eq__ may change it. */
int64_t mfox_array_find(const MfoxArray *t, const void *x, MfoxEqual equal) {
    for (int64_t i = 0; i < t->len; i++) {
        const char *cell = t->cells + i * t->cell_size;
        if (equal ? equal(cell, x) : memcmp(cell, x, (size_t)t->cell_size) == 0) return i;
    }
    return -1;
}

/* t.reverse(): in place, cell by cell (the counts do not change). */
void mfox_array_reverse(MfoxArray *t) {
    int64_t size = t->cell_size;
    char tmp[64];
    char *swap = size <= (int64_t)sizeof tmp ? tmp : malloc((size_t)size);
    if (!swap) out_of_memory();
    for (int64_t i = 0, j = t->len - 1; i < j; i++, j--) {
        char *a = t->cells + i * size, *b = t->cells + j * size;
        memcpy(swap, a, (size_t)size);
        memcpy(a, b, (size_t)size);
        memcpy(b, swap, (size_t)size);
    }
    if (swap != tmp) free(swap);
}

/* t.sort(less): a stable merge sort (§4.2). less(f, a, b) receives the addresses of two cells and
   calls the mfox function f. While it runs, the array looks empty (its cells are set aside): a less
   that reads the array finds nothing, and one that changes it causes a panic afterwards. */
void mfox_array_sort(MfoxArray *t, MfoxLess less, void *f, const char *file, int64_t line, int64_t column) {
    int64_t n = t->len, size = t->cell_size;
    if (n < 2) return;
    char *cells = t->cells;
    int64_t cap = t->cap;
    t->cells = NULL;
    t->len = 0;
    t->cap = 0;
    char *tmp = malloc((size_t)(n * size));
    if (!tmp) out_of_memory();
    char *src = cells, *dst = tmp;
    for (int64_t width = 1; width < n; width *= 2) {
        for (int64_t lo = 0; lo < n; lo += 2 * width) {
            int64_t mid = lo + width < n ? lo + width : n;
            int64_t hi = lo + 2 * width < n ? lo + 2 * width : n;
            int64_t i = lo, j = mid, k = lo;
            while (i < mid && j < hi) {
                /* stable: the right one goes first only if it is strictly before */
                if (less(f, src + j * size, src + i * size)) memcpy(dst + k++ * size, src + j++ * size, (size_t)size);
                else memcpy(dst + k++ * size, src + i++ * size, (size_t)size);
            }
            if (i < mid) memcpy(dst + k * size, src + i * size, (size_t)((mid - i) * size));
            k += mid - i;
            if (j < hi) memcpy(dst + k * size, src + j * size, (size_t)((hi - j) * size));
        }
        char *swap = src;
        src = dst;
        dst = swap;
    }
    if (src != cells) memcpy(cells, src, (size_t)(n * size));
    free(tmp);
    if (t->len != 0) mfox_panic(file, line, column, "the array was modified during sort");
    free(t->cells);
    t->cells = cells;
    t->len = n;
    t->cap = cap;
}

void *mfox_array_push(MfoxArray *t) {
    if (t->len == t->cap) array_grow(t, t->cap < 4 ? 4 : t->cap * 2);
    return t->cells + t->len++ * t->cell_size;
}

/* t.insert(i, x): a new cell at i (0 to len), the following ones shifted; the caller stores x in it. */
void *mfox_array_insert(MfoxArray *t, int64_t i, const char *file, int64_t line, int64_t column) {
    if (i < 0 || i > t->len) {
        char message[128];
        snprintf(message, sizeof message, "insert(%lld): position out of bounds (length %lld)", (long long)i,
                 (long long)t->len);
        mfox_panic(file, line, column, message);
    }
    mfox_array_push(t);
    char *cell = t->cells + i * t->cell_size;
    memmove(cell + t->cell_size, cell, (size_t)((t->len - 1 - i) * t->cell_size));
    return cell;
}

/* t.pop(): the last cell is copied to out (the value moves to the caller) and removed. */
void mfox_array_pop(MfoxArray *t, void *out, const char *file, int64_t line, int64_t column) {
    if (t->len == 0) mfox_panic(file, line, column, "pop on an empty array");
    t->len--;
    char *cell = t->cells + t->len * t->cell_size;
    memcpy(out, cell, (size_t)t->cell_size);
    memset(cell, 0, (size_t)t->cell_size);
}

/* t.remove(i): cell i is copied to out (the value moves to the caller); the following ones are shifted. */
void mfox_array_remove(MfoxArray *t, int64_t i, void *out, const char *file, int64_t line, int64_t column) {
    if (i < 0 || i >= t->len) mfox_panic_index(file, line, column, i, t->len);
    char *cell = t->cells + i * t->cell_size;
    memcpy(out, cell, (size_t)t->cell_size);
    memmove(cell, cell + t->cell_size, (size_t)((t->len - 1 - i) * t->cell_size));
    t->len--;
    memset(t->cells + t->len * t->cell_size, 0, (size_t)t->cell_size);
}

/* t.clear(): the length goes back to 0 (the capacity stays); counted values are released. */
void mfox_array_clear(MfoxArray *t) {
    int64_t n = t->len;
    t->len = 0; /* first: releasing a value cannot reach the cells any more */
    if (t->refs) {
        for (int64_t i = 0; i < n; i++) cell_release(t->refs, t->cells + i * t->cell_size);
    } else if (n > 0) { /* an empty array may have no cells at all */
        memset(t->cells, 0, (size_t)(n * t->cell_size));
    }
}

/* ---------- Operations on str (§4.2): positions in bytes ---------- */

/* A slice of a str never cuts inside a character (§4.2): a str is always valid UTF-8. A byte
   10xxxxxx at either end is inside one. */
static void check_boundary(const MfoxStr *s, int64_t a, int64_t b, int64_t at, int64_t open, const char *file, int64_t line,
                           int64_t column) {
    if (at >= s->len || ((unsigned char)s->bytes[at] & 0xC0) != 0x80) return;
    char message[160];
    if (open == 1)
        snprintf(message, sizeof message, "slice [%lld..]: byte %lld is inside a character", (long long)a, (long long)at);
    else if (open == 2)
        snprintf(message, sizeof message, "slice [..%lld]: byte %lld is inside a character", (long long)b, (long long)at);
    else
        snprintf(message, sizeof message, "slice [%lld..%lld]: byte %lld is inside a character", (long long)a, (long long)b,
                 (long long)at);
    mfox_panic(file, line, column, message);
}

MfoxStr *mfox_str_slice(MfoxStr *s, int64_t a, int64_t b, int64_t open, const char *file, int64_t line, int64_t column) {
    check_slice(a, b, s->len, open, file, line, column);
    check_boundary(s, a, b, a, open, file, line, column);
    check_boundary(s, a, b, b, open, file, line, column);
    if (a == 0 && b == s->len) { /* the whole str: shared */
        mfox_retain(s);
        return s;
    }
    return str_from(s->bytes + a, b - a);
}

/* Position of the first sub in s from `from`, or -1. */
static int64_t str_find_from(const MfoxStr *s, const MfoxStr *sub, int64_t from) {
    if (sub->len == 0) return from;
    const char *p = s->bytes + from, *end = s->bytes + s->len - sub->len + 1;
    while (p < end) {
        p = memchr(p, sub->bytes[0], (size_t)(end - p));
        if (!p) return -1;
        if (memcmp(p, sub->bytes, (size_t)sub->len) == 0) return p - s->bytes;
        p++;
    }
    return -1;
}

int64_t mfox_str_find(const MfoxStr *s, const MfoxStr *sub) { return str_find_from(s, sub, 0); }

bool mfox_str_starts_with(const MfoxStr *s, const MfoxStr *p) {
    return p->len <= s->len && memcmp(s->bytes, p->bytes, (size_t)p->len) == 0;
}

bool mfox_str_ends_with(const MfoxStr *s, const MfoxStr *p) {
    return p->len <= s->len && memcmp(s->bytes + s->len - p->len, p->bytes, (size_t)p->len) == 0;
}

MfoxArray *mfox_str_split(const MfoxStr *s, const MfoxStr *sep, const char *file, int64_t line, int64_t column) {
    if (sep->len == 0) mfox_panic(file, line, column, "split: the separator is empty");
    MfoxArray *t = mfox_array_new_acyclic(sizeof(void *), one_ref, 4);       /* str[] */
    int64_t start = 0;
    for (;;) {
        int64_t k = str_find_from(s, sep, start);
        int64_t end = k < 0 ? s->len : k;
        *(MfoxStr **)mfox_array_push(t) = str_from(s->bytes + start, end - start);
        if (k < 0) return t;
        start = k + sep->len;
    }
}

MfoxStr *mfox_str_join(const MfoxStr *sep, const MfoxArray *parts) {
    MfoxStr **p = (MfoxStr **)parts->cells;
    int64_t n = 0;
    for (int64_t i = 0; i < parts->len; i++) {
        int64_t add = p[i]->len + (i > 0 ? sep->len : 0);
        if (n > INT64_MAX - (int64_t)sizeof(MfoxStr) - 1 - add) out_of_memory();
        n += add;
    }
    MfoxStr *r = str_new(n);
    char *o = r->bytes;
    for (int64_t i = 0; i < parts->len; i++) {
        if (i > 0) {
            memcpy(o, sep->bytes, (size_t)sep->len);
            o += sep->len;
        }
        memcpy(o, p[i]->bytes, (size_t)p[i]->len);
        o += p[i]->len;
    }
    return r;
}

bool mfox_str_contains(const MfoxStr *s, const MfoxStr *sub) { return str_find_from(s, sub, 0) >= 0; }

static bool ascii_space(char c) { return c == ' ' || c == '\t' || c == '\n' || c == '\r'; }

/* s.trim(): without the ASCII spaces at both ends; s itself (shared) when there is none. */
MfoxStr *mfox_str_trim(MfoxStr *s) {
    int64_t a = 0, b = s->len;
    while (a < b && ascii_space(s->bytes[a])) a++;
    while (b > a && ascii_space(s->bytes[b - 1])) b--;
    if (a == 0 && b == s->len) {
        mfox_retain(s);
        return s;
    }
    return str_from(s->bytes + a, b - a);
}

/* s.replace(old, new): every occurrence of old (not empty), from left to right. */
MfoxStr *mfox_str_replace(MfoxStr *s, const MfoxStr *old, const MfoxStr *new_text, const char *file, int64_t line,
                          int64_t column) {
    if (old->len == 0) mfox_panic(file, line, column, "replace: the text to replace is empty");
    int64_t k = str_find_from(s, old, 0);
    if (k < 0) {
        mfox_retain(s);
        return s;
    }
    MfoxStrBuilder b = local_builder(s->len);
    int64_t start = 0;
    while (k >= 0) {
        builder_append(&b, s->bytes + start, k - start);
        builder_append(&b, new_text->bytes, new_text->len);
        start = k + old->len;
        k = str_find_from(s, old, start);
    }
    builder_append(&b, s->bytes + start, s->len - start);
    MfoxStr *r = str_from(b.bytes ? b.bytes : "", b.len);
    free(b.bytes);
    return r;
}

/* s.lines(): cut on \n and \r\n; a final \n does not make an empty line, and "" has no line. */
MfoxArray *mfox_str_lines(const MfoxStr *s) {
    MfoxArray *t = mfox_array_new_acyclic(sizeof(void *), one_ref, 4);       /* str[] */
    int64_t start = 0;
    while (start < s->len) {
        const char *nl = memchr(s->bytes + start, '\n', (size_t)(s->len - start));
        int64_t end = nl ? nl - s->bytes : s->len;
        int64_t cut = end;
        if (nl && cut > start && s->bytes[cut - 1] == '\r') cut--;
        *(MfoxStr **)mfox_array_push(t) = str_from(s->bytes + start, cut - start);
        start = end + 1;
    }
    return t;
}

/* The character starting at b[i] (n bytes in all) and its length; -1 for bytes that are not valid
   UTF-8 (a slice can cut a character): they are copied as they are. */
static int32_t utf8_decode(const unsigned char *b, int64_t i, int64_t n, int *length) {
    *length = 1;
    unsigned c = b[i];
    if (c < 0x80) return (int32_t)c;
    int count;
    uint32_t cp, min;
    if ((c & 0xE0) == 0xC0) { count = 2; cp = c & 0x1F; min = 0x80; }
    else if ((c & 0xF0) == 0xE0) { count = 3; cp = c & 0x0F; min = 0x800; }
    else if ((c & 0xF8) == 0xF0) { count = 4; cp = c & 0x07; min = 0x10000; }
    else return -1;
    if (i + count > n) return -1;
    for (int k = 1; k < count; k++) {
        if ((b[i + k] & 0xC0) != 0x80) return -1;
        cp = (cp << 6) | (b[i + k] & 0x3F);
    }
    if (cp < min || cp > 0x10FFFF || (cp >= 0xD800 && cp <= 0xDFFF)) return -1;
    *length = count;
    return (int32_t)cp;
}

/* ---------- str(t) of a container (§4.6): a str or a char written as in the code. */

/* The escape of c, or NULL if it is written as it is; quote: the quote of the literal. */
static const char *escape_of(int32_t c, char quote, char room[16]) {
    if (c == quote) return quote == '"' ? "\\\"" : "\\'";
    switch (c) {
    case '\\': return "\\\\";
    case '\n': return "\\n";
    case '\t': return "\\t";
    case '\r': return "\\r";
    case 0: return "\\0";
    default: break;
    }
    if (c < 0x20 || c == 0x7F) {
        snprintf(room, 16, "\\u{%x}", (unsigned)c);
        return room;
    }
    return NULL;
}

/* "…": the n bytes at p between double quotes, escaped; a byte that is not valid UTF-8 gives U+FFFD. */
void mfox_builder_add_quoted(MfoxStrBuilder *b, const char *p, int64_t n) {
    builder_append(b, "\"", 1);
    const unsigned char *u = (const unsigned char *)p;
    int64_t copied = 0;           /* bytes before i not yet written: written in one piece */
    for (int64_t i = 0; i < n;) {
        int length;
        int32_t c = utf8_decode(u, i, n, &length);
        char room[16];
        const char *escape = c < 0 ? "\xEF\xBF\xBD" : escape_of(c, '"', room);
        if (escape) {
            builder_append(b, p + copied, i - copied);
            builder_append(b, escape, (int64_t)strlen(escape));
            copied = i + length;
        }
        i += length;
    }
    builder_append(b, p + copied, n - copied);
    builder_append(b, "\"", 1);
}

/* 'c': a char between single quotes, escaped. */
void mfox_builder_add_quoted_char(MfoxStrBuilder *b, int32_t c) {
    char room[16];
    builder_append(b, "'", 1);
    const char *escape = escape_of(c, '\'', room);
    if (escape) {
        builder_append(b, escape, (int64_t)strlen(escape));
    } else {
        char o[4];
        builder_append(b, o, utf8_encode(c, o));
    }
    builder_append(b, "'", 1);
}

/* The simple mapping of c in a table of mfox_case.h (§4.2), by binary search. */
static int32_t case_map(const MfoxCaseRange *r, int n, int32_t c) {
    int lo = 0, hi = n - 1;
    while (lo <= hi) {
        int mid = (lo + hi) / 2;
        if (c < r[mid].first) hi = mid - 1;
        else if (c > r[mid].last) lo = mid + 1;
        else return (c - r[mid].first) % r[mid].stride == 0 ? c + r[mid].delta : c;
    }
    return c;
}

static bool in_set(const MfoxCharRange *r, int n, int32_t c) {
    int lo = 0, hi = n - 1;
    while (lo <= hi) {
        int mid = (lo + hi) / 2;
        if (c < r[mid].first) hi = mid - 1;
        else if (c > r[mid].last) lo = mid + 1;
        else return true;
    }
    return false;
}

#define SET_SIZE(t) ((int)(sizeof t / sizeof *t))

static bool case_ignorable(int32_t c) { return in_set(mfox_ignorable_ranges, SET_SIZE(mfox_ignorable_ranges), c); }
static bool cased(int32_t c) { return in_set(mfox_cased_ranges, SET_SIZE(mfox_cased_ranges), c); }

/* The character that ends just before b[i], and where it starts; -1 for bytes that are not valid UTF-8. */
static int32_t utf8_before(const unsigned char *b, int64_t i, int64_t *start) {
    int64_t j = i - 1;
    while (j > 0 && i - j < 4 && (b[j] & 0xC0) == 0x80) j--;
    int length;
    int32_t c = utf8_decode(b, j, i, &length);
    if (c < 0 || j + length != i) {
        *start = i - 1;
        return -1;
    }
    *start = j;
    return c;
}

/* "Σ" at b[i] (2 bytes) lowers to "ς" at the end of a word: after a cased letter and not before one,
   the case-ignorable characters being skipped (Final_Sigma of Unicode, as in CPython). */
static bool final_sigma(const unsigned char *b, int64_t i, int64_t n) {
    int64_t j = i;
    int32_t c = -1;
    while (j > 0) {
        c = utf8_before(b, j, &j);
        if (c < 0 || !case_ignorable(c)) break;
    }
    if (c < 0 || !cased(c) || case_ignorable(c)) return false;
    j = i + 2;
    while (j < n) {
        int length;
        c = utf8_decode(b, j, n, &length);
        if (c < 0) return true;
        if (!case_ignorable(c)) return !cased(c);
        j += length;
    }
    return true;
}

/* s.lower(), s.upper(): one character for one character (the simple mapping of Unicode), so the
   new str is built in one pass; ASCII without a table. */
static MfoxStr *str_case(MfoxStr *s, bool upper) {
    const MfoxCaseRange *table = upper ? mfox_upper_ranges : mfox_lower_ranges;
    int n = upper ? (int)(sizeof mfox_upper_ranges / sizeof *mfox_upper_ranges)
                  : (int)(sizeof mfox_lower_ranges / sizeof *mfox_lower_ranges);
    const unsigned char *b = (const unsigned char *)s->bytes;
    MfoxStrBuilder out = local_builder(s->len + 8);
    int64_t i = 0;
    while (i < s->len) {
        unsigned c = b[i];
        if (c < 0x80) {
            char a = (char)c;
            if (upper && c >= 'a' && c <= 'z') a = (char)(c - 32);
            else if (!upper && c >= 'A' && c <= 'Z') a = (char)(c + 32);
            builder_append(&out, &a, 1);
            i++;
            continue;
        }
        int length;
        int32_t cp = utf8_decode(b, i, s->len, &length);
        if (cp < 0) {
            builder_append(&out, s->bytes + i, 1);
        } else {
            char o[4];
            int32_t m = cp == 0x3A3 && !upper && final_sigma(b, i, s->len) ? 0x3C2 : case_map(table, n, cp);
            builder_append(&out, o, utf8_encode(m, o));
        }
        i += length;
    }
    MfoxStr *r = str_from(out.bytes ? out.bytes : "", out.len);
    free(out.bytes);
    return r;
}

MfoxStr *mfox_str_lower(MfoxStr *s) { return str_case(s, false); }
MfoxStr *mfox_str_upper(MfoxStr *s) { return str_case(s, true); }

MfoxArray *mfox_str_bytes(const MfoxStr *s) {
    MfoxArray *t = mfox_array_new(1, 0, s->len);
    if (s->len) memcpy(t->cells, s->bytes, (size_t)s->len);
    t->len = s->len;
    return t;
}

/* s.chars() (§4.2): an invalid byte is a fault of the program, most often a slice cut inside a
   character; the panic gives its place in bytes. */
static _Noreturn void chars_invalid(int64_t at, const char *file, int64_t line, int64_t column) {
    char message[96];
    snprintf(message, sizeof message, "chars(): invalid UTF-8 at byte %lld (a slice cut inside a character?)", (long long)at);
    mfox_panic(file, line, column, message);
}

/* The characters of s, in a char[]. */
MfoxArray *mfox_str_chars(const MfoxStr *s, const char *file, int64_t line, int64_t column) {
    MfoxArray *t = mfox_array_new(4, 0, s->len);
    const unsigned char *b = (const unsigned char *)s->bytes;
    int32_t *cells = (int32_t *)t->cells;
    int64_t n = 0;
    for (int64_t i = 0; i < s->len;) {
        int length;
        int32_t c = utf8_decode(b, i, s->len, &length);
        if (c < 0) chars_invalid(i, file, line, column);
        cells[n++] = c;
        i += length;
    }
    t->len = n;
    return t;
}

/* s.chars().len, without the array. */
int64_t mfox_str_char_count(const MfoxStr *s, const char *file, int64_t line, int64_t column) {
    const unsigned char *b = (const unsigned char *)s->bytes;
    int64_t n = 0;
    for (int64_t i = 0; i < s->len; n++) {
        if (b[i] < 0x80) { i++; continue; }
        int length;
        if (utf8_decode(b, i, s->len, &length) < 0) chars_invalid(i, file, line, column);
        i += length;
    }
    return n;
}

/* for (c in s.chars()): the character at byte i into *c, and its length in bytes. */
int64_t mfox_str_char_at(const MfoxStr *s, int64_t i, int32_t *c, const char *file, int64_t line, int64_t column) {
    const unsigned char *b = (const unsigned char *)s->bytes;
    if (b[i] < 0x80) {
        *c = b[i];
        return 1;
    }
    int length;
    int32_t cp = utf8_decode(b, i, s->len, &length);
    if (cp < 0) chars_invalid(i, file, line, column);
    *c = cp;
    return length;
}

/* The length of s cut at most at max bytes, never inside a character (a message stays valid UTF-8). */
static int cut_length(const MfoxStr *s, int max) {
    if (s->len <= max) return (int)s->len;
    int n = max;
    while (n > 0 && ((unsigned char)s->bytes[n] & 0xC0) == 0x80) n--;
    return n;
}

/* A new ParseError (its class is given by the compiled program, §11.6) whose message is `what`
   preceded by s in quotes, cut after 60 bytes (not inside a character), and whose text is s. */
static void *new_error(const MfoxClass *cls, const MfoxStr *s, const char *what) {
    char message[160];
    int n = cut_length(s, 60);
    int k = 0; /* copied with memcpy: s may hold NUL bytes */
    message[k++] = '"';
    memcpy(message + k, s->bytes, (size_t)n);
    k += n;
    k += snprintf(message + k, sizeof message - (size_t)k, "\"%s %s", s->len > 60 ? "…" : "", what);
    void *e = mfox_alloc((int64_t)(sizeof(MfoxHeader) + 2 * sizeof(void *)), cls);
    *(MfoxStr **)((char *)e + sizeof(MfoxHeader)) = str_from(message, k);
    mfox_retain((void *)s);
    *(const MfoxStr **)((char *)e + sizeof(MfoxHeader) + sizeof(void *)) = s;
    return e;
}

/* "[+-]digits" in base 10, without spaces nor "_" (§4.6). */
void *mfox_str_to_int(const MfoxStr *s, int64_t *out, const MfoxClass *error_class) {
    *out = 0;
    int64_t i = 0, v = 0;
    int negative = 0;
    if (i < s->len && (s->bytes[i] == '+' || s->bytes[i] == '-')) negative = s->bytes[i++] == '-';
    if (i == s->len) return new_error(error_class, s, "is not an int");
    for (; i < s->len; i++) {
        char c = s->bytes[i];
        if (c < '0' || c > '9') return new_error(error_class, s, "is not an int");
        /* accumulated negatively, so that -9223372036854775808 fits */
        int d = c - '0';
        if (v < (INT64_MIN + d) / 10) return new_error(error_class, s, "is too large for an int");
        v = v * 10 - d;
    }
    if (!negative && v == INT64_MIN) return new_error(error_class, s, "is too large for an int");
    *out = negative ? v : -v;
    return NULL;
}

/* "[+-]digits[.digits][e[+-]digits]" (".5" and "5." too), without spaces, "_", inf nor nan (§4.6). */
void *mfox_str_to_float(const MfoxStr *s, double *out, const MfoxClass *error_class) {
    *out = 0;
    const char *b = s->bytes;
    int64_t i = 0, n = s->len, digits = 0;
    if (i < n && (b[i] == '+' || b[i] == '-')) i++;
    while (i < n && b[i] >= '0' && b[i] <= '9') i++, digits++;
    if (i < n && b[i] == '.') {
        i++;
        while (i < n && b[i] >= '0' && b[i] <= '9') i++, digits++;
    }
    if (digits > 0 && i < n && (b[i] == 'e' || b[i] == 'E')) {
        i++;
        if (i < n && (b[i] == '+' || b[i] == '-')) i++;
        int64_t e = 0;
        while (i < n && b[i] >= '0' && b[i] <= '9') i++, e++;
        if (e == 0) digits = 0;
    }
    if (digits == 0 || i != n) return new_error(error_class, s, "is not a float");
    double d = strtod(b, NULL); /* the str is followed by a 0 */
    if (isinf(d)) return new_error(error_class, s, "is too large for a float");
    *out = d;
    return NULL;
}

/* Valid UTF-8 (shortest forms, no surrogates, at most U+10FFFF): -1, otherwise the first invalid byte. */
static int64_t utf8_error(const unsigned char *b, int64_t n) {
    int64_t i = 0;
    while (i < n) {
        unsigned c = b[i];
        if (c < 0x80) { i++; continue; }
        int count;
        uint32_t cp, min;
        if ((c & 0xE0) == 0xC0) { count = 2; cp = c & 0x1F; min = 0x80; }
        else if ((c & 0xF0) == 0xE0) { count = 3; cp = c & 0x0F; min = 0x800; }
        else if ((c & 0xF8) == 0xF0) { count = 4; cp = c & 0x07; min = 0x10000; }
        else return i;
        if (i + count > n) return i;
        for (int k = 1; k < count; k++) {
            if ((b[i + k] & 0xC0) != 0x80) return i;
            cp = (cp << 6) | (b[i + k] & 0x3F);
        }
        if (cp < min || cp > 0x10FFFF || (cp >= 0xD800 && cp <= 0xDFFF)) return i;
        i += count;
    }
    return -1;
}

/* The bytes as text, each byte that is not valid UTF-8 replaced by U+FFFD. */
static MfoxStr *str_lossy(const unsigned char *b, int64_t n) {
    MfoxStrBuilder out = local_builder(n + 8);
    int64_t i = 0;
    while (i < n) {
        int64_t bad = utf8_error(b + i, n - i);
        int64_t good = bad < 0 ? n - i : bad;
        builder_append(&out, (const char *)b + i, good);
        i += good;
        if (bad >= 0) {
            builder_append(&out, "\xEF\xBF\xBD", 3);
            i++;
        }
    }
    MfoxStr *r = str_from(out.bytes ? out.bytes : "", out.len);
    free(out.bytes);
    return r;
}

/* A text from C is valid UTF-8 (§4.2): an extern '-> cstr' of the program is checked at the call. */
bool mfox_cstr_valid(const char *s) { return utf8_error((const unsigned char *)s, (int64_t)strlen(s)) < 0; }

/* A copy of the C text s where each invalid byte is U+FFFD (as in the text of str.from_bytes), or
   NULL if s is valid UTF-8: for the texts the system gives (arguments, environment). */
static char *cstr_lossy(const char *s) {
    int64_t n = (int64_t)strlen(s);
    if (utf8_error((const unsigned char *)s, n) < 0) return NULL;
    MfoxStr *t = str_lossy((const unsigned char *)s, n);
    char *r = malloc((size_t)t->len + 1);
    if (!r) out_of_memory();
    memcpy(r, t->bytes, (size_t)t->len);
    r[t->len] = 0;
    mfox_release(t);
    return r;
}

/* str.from_bytes(t): the str, or a ParseError (its class is given by the compiled program, §11.6)
   whose text is the bytes decoded, each invalid byte replaced by U+FFFD. */
void *mfox_str_from_bytes(const MfoxArray *t, MfoxStr **out, const MfoxClass *error_class) {
    *out = NULL;
    int64_t bad = utf8_error((const unsigned char *)t->cells, t->len);
    if (bad >= 0) {
        char message[96];
        int k = snprintf(message, sizeof message, "invalid UTF-8 at byte %lld", (long long)bad);
        void *e = mfox_alloc((int64_t)(sizeof(MfoxHeader) + 2 * sizeof(void *)), error_class);
        *(MfoxStr **)((char *)e + sizeof(MfoxHeader)) = str_from(message, k);
        *(MfoxStr **)((char *)e + sizeof(MfoxHeader) + sizeof(void *)) = str_lossy((const unsigned char *)t->cells, t->len);
        return e;
    }
    *out = str_from(t->cells ? t->cells : "", t->len);
    return NULL;
}

/* str.from_chars(t): the str of these characters, the inverse of s.chars() (§4.2). A char is
   always a Unicode scalar value (char(n) panics otherwise), so it cannot fail. */
MfoxStr *mfox_str_from_chars(const MfoxArray *t) {
    const int32_t *c = (const int32_t *)t->cells;
    int64_t n = 0;
    for (int64_t k = 0; k < t->len; k++) {
        uint32_t u = (uint32_t)c[k];
        n += u < 0x80 ? 1 : u < 0x800 ? 2 : u < 0x10000 ? 3 : 4;
    }
    MfoxStr *r = str_new(n);
    char *o = r->bytes;
    for (int64_t k = 0; k < t->len; k++) o += utf8_encode(c[k], o);
    return r;
}

/* ---------- Repetition (§7.2) ---------- */

static void repeat_count(int64_t n, const char *what, const char *file, int64_t line, int64_t column) {
    if (n >= 0) return;
    char message[128];
    snprintf(message, sizeof message, "%s cannot be repeated a negative number of times (%lld)", what, (long long)n);
    mfox_panic(file, line, column, message);
}

MfoxStr *mfox_str_repeat(const MfoxStr *s, int64_t n, const char *file, int64_t line, int64_t column) {
    repeat_count(n, "a str", file, line, column);
    if (s->len == 0 || n == 0) return str_new(0);    /* at once: "" * n would loop n times for nothing */
    if (n > (INT64_MAX - (int64_t)sizeof(MfoxStr) - 1) / s->len) out_of_memory();
    MfoxStr *r = str_new(s->len * n);
    for (int64_t k = 0; k < n; k++) memcpy(r->bytes + k * s->len, s->bytes, (size_t)s->len);
    return r;
}

/* The cells are copied n times; references are retained: the same object n times (§7.2). */
MfoxArray *mfox_array_repeat(const MfoxArray *t, int64_t n, const char *file, int64_t line, int64_t column) {
    repeat_count(n, "an array", file, line, column);
    if (t->len && n > INT64_MAX / 2 / t->cell_size / t->len) out_of_memory();
    int64_t len = t->len * n;
    MfoxArray *r = array_like(t, len);
    for (int64_t k = 0; t->len && k < n; k++) memcpy(r->cells + k * t->len * t->cell_size, t->cells, (size_t)(t->len * t->cell_size));
    r->len = len;
    for (int64_t i = 0; i < len; i++) cell_retain(r->refs, r->cells + i * r->cell_size);
    return r;
}

/* ---------- {K: V} (§4.5) ---------- */

typedef struct {
    int64_t key;
    int64_t used;
} DictEntry; /* followed by the value */

static DictEntry *entry(const MfoxDict *d, int64_t i) { return (DictEntry *)(d->entries + i * d->entry_size); }
static void *entry_value(DictEntry *e) { return (char *)e + sizeof(DictEntry); }

/* Hashing (§4.5): SipHash-1-3 with a key drawn at random when the process starts, for the str, the
   keys stored as themselves and the hash of a custom key: who sends the keys (a JSON document, the
   lines of a connection) cannot choose them so that they all land in the same slots. The order of
   a dictionary is that of insertion: it does not depend on the hash. str.__hash__() changes from
   one run to the next; int.__hash__() is the int itself. random.seed does not touch this key. */
static uint64_t hash_key[2];

__attribute__((constructor)) static void hash_key_start(void) {
    if (getrandom(hash_key, sizeof hash_key, 0) == (ssize_t)sizeof hash_key) return;
    struct timespec ts;           /* no getrandom: the best that is left */
    clock_gettime(CLOCK_REALTIME, &ts);
    uint64_t x = (uint64_t)ts.tv_sec * 1000000007u ^ (uint64_t)ts.tv_nsec ^ ((uint64_t)getpid() << 32) ^ (uint64_t)(uintptr_t)&ts;
    for (int i = 0; i < 2; i++) {
        uint64_t z = (x += 0x9E3779B97F4A7C15ull);
        z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull;
        z = (z ^ (z >> 27)) * 0x94D049BB133111EBull;
        hash_key[i] = z ^ (z >> 31);
    }
}

#define SIP_ROTL(x, b) (uint64_t)(((x) << (b)) | ((x) >> (64 - (b))))
#define SIP_ROUND                                                              \
    do {                                                                       \
        v0 += v1; v1 = SIP_ROTL(v1, 13); v1 ^= v0; v0 = SIP_ROTL(v0, 32);      \
        v2 += v3; v3 = SIP_ROTL(v3, 16); v3 ^= v2;                             \
        v0 += v3; v3 = SIP_ROTL(v3, 21); v3 ^= v0;                             \
        v2 += v1; v1 = SIP_ROTL(v1, 17); v1 ^= v2; v2 = SIP_ROTL(v2, 32);      \
    } while (0)

/* SipHash-1-3 of n bytes (one round per block, three at the end). */
static uint64_t siphash13(const unsigned char *p, size_t n) {
    uint64_t v0 = 0x736f6d6570736575ull ^ hash_key[0], v1 = 0x646f72616e646f6dull ^ hash_key[1];
    uint64_t v2 = 0x6c7967656e657261ull ^ hash_key[0], v3 = 0x7465646279746573ull ^ hash_key[1];
    size_t whole = n - n % 8;
    for (size_t i = 0; i < whole; i += 8) {
        uint64_t m;
        memcpy(&m, p + i, 8);     /* little-endian (x86-64, AArch64) */
        v3 ^= m;
        SIP_ROUND;
        v0 ^= m;
    }
    uint64_t b = (uint64_t)n << 56;
    for (size_t i = 0; i < n % 8; i++) b |= (uint64_t)p[whole + i] << (8 * i);
    v3 ^= b;
    SIP_ROUND;
    v0 ^= b;
    v2 ^= 0xff;
    SIP_ROUND;
    SIP_ROUND;
    SIP_ROUND;
    return v0 ^ v1 ^ v2 ^ v3;
}

/* The same for one 64-bit word (a key stored as itself, or the hash of a custom key). */
static inline uint64_t hash_word(uint64_t m) {
    uint64_t v0 = 0x736f6d6570736575ull ^ hash_key[0], v1 = 0x646f72616e646f6dull ^ hash_key[1];
    uint64_t v2 = 0x6c7967656e657261ull ^ hash_key[0], v3 = 0x7465646279746573ull ^ hash_key[1];
    v3 ^= m;
    SIP_ROUND;
    v0 ^= m;
    uint64_t b = (uint64_t)8 << 56;
    v3 ^= b;
    SIP_ROUND;
    v0 ^= b;
    v2 ^= 0xff;
    SIP_ROUND;
    SIP_ROUND;
    SIP_ROUND;
    return v0 ^ v1 ^ v2 ^ v3;
}

int64_t mfox_str_hash(const MfoxStr *s) { return (int64_t)siphash13((const unsigned char *)s->bytes, (size_t)s->len); }

/* The hash of a tuple (§4.5): h, that of the fields before, combined with x, that of the next one. */
int64_t mfox_hash_combine(int64_t h, int64_t x) {
    uint64_t pair[2] = {(uint64_t)h, (uint64_t)x};
    return (int64_t)siphash13((const unsigned char *)pair, sizeof pair);
}

/* Keys held by the dictionary: retained when added, released when removed. */
static bool counted_keys(const MfoxDict *d) { return d->key_kind == MFOX_KEY_STR || d->key_kind == MFOX_KEY_CUSTOM; }

/* The __hash__ and the __eq__ of a custom key are functions of the program: while one runs, the
   dictionary must not change (its entries and its index would move under the lookup, and a key
   could be freed while its own method runs). d->probing names the method running, the innermost. */
static uint64_t key_hash(MfoxDict *d, int64_t key) {
    if (d->key_kind == MFOX_KEY_STR) return (uint64_t)mfox_str_hash((const MfoxStr *)(intptr_t)key);
    if (d->key_kind != MFOX_KEY_CUSTOM) return hash_word((uint64_t)key);
    const char *saved = d->probing;
    d->probing = "__hash__";
    uint64_t h = (uint64_t)d->key_ops->hash(key);
    d->probing = saved;
    return hash_word(h); /* the __hash__ goes through the hash too: it may be a poor one */
}

static bool key_equal(MfoxDict *d, int64_t a, int64_t b) {
    if (d->key_kind == MFOX_KEY_STR) return mfox_str_equal((const MfoxStr *)(intptr_t)a, (const MfoxStr *)(intptr_t)b);
    if (d->key_kind != MFOX_KEY_CUSTOM) return a == b;
    if (a == b) return true;
    const char *saved = d->probing;
    d->probing = "__eq__";
    bool same = d->key_ops->equal(a, b);
    d->probing = saved;
    return same;
}

/* A change of d (an insertion, an assignment, a removal) while a lookup runs the __eq__ or the
   __hash__ of a key. */
static void dict_changing(MfoxDict *d, const char *file, int64_t line, int64_t column) {
    if (!d->probing) return;
    char message[128];
    snprintf(message, sizeof message, "the dictionary was modified during a lookup, by the %s of one of its keys", d->probing);
    mfox_panic(file, line, column, message);
}

/* Slot of the index for key (its entry, or the empty slot where it would go). Keys stored as
   themselves (int, char, bool, byte, enumerations): compared directly. */
static inline int64_t *index_slot(MfoxDict *d, int64_t key) {
    uint64_t mask = (uint64_t)(2 * d->cap - 1);
    if (d->key_kind != MFOX_KEY_STR && d->key_kind != MFOX_KEY_CUSTOM) {
        for (uint64_t i = hash_word((uint64_t)key) & mask;; i = (i + 1) & mask) {
            int64_t *slot = &d->index[i];
            if (*slot == 0) return slot;
            DictEntry *e = entry(d, *slot - 1);
            if (e->key == key && e->used) return slot;
        }
    }
    for (uint64_t i = key_hash(d, key) & mask;; i = (i + 1) & mask) {
        int64_t *slot = &d->index[i];
        if (*slot == 0) return slot;
        DictEntry *e = entry(d, *slot - 1);
        if (e->used && key_equal(d, e->key, key)) return slot;
    }
}

/* The empty slot of the index for a key known to be absent, of hash h (the index being rebuilt):
   no comparison, so no __eq__ is called. */
static int64_t *index_free_slot(MfoxDict *d, uint64_t h) {
    uint64_t mask = (uint64_t)(2 * d->cap - 1);
    for (uint64_t i = h & mask;; i = (i + 1) & mask)
        if (d->index[i] == 0) return &d->index[i];
}

static void dict_free(void *object) {
    MfoxDict *d = object;
    for (int64_t i = 0; i < d->count; i++) {
        DictEntry *e = entry(d, i);
        if (!e->used) continue;
        if (counted_keys(d)) mfox_release((void *)(intptr_t)e->key);
        cell_release(d->value_refs, entry_value(e));
    }
    free(d->entries);
    free(d->index);
}

const MfoxClass mfox_class_dict = {"dict", dict_free, NULL, NULL, NULL};

/* Room for one more entry: the removed entries are dropped, the capacity doubles if needed, and
   the index is rebuilt (at most half full: there is always an empty slot). The hashes are computed
   first, while d is whole: a __hash__ that looks d up finds it as it is. */
static void dict_grow(MfoxDict *d) {
    uint64_t *hashes = NULL;
    if (d->len > 0) {
        hashes = malloc((size_t)d->len * sizeof *hashes);
        if (!hashes) out_of_memory();
    }
    int64_t n = 0;
    for (int64_t i = 0; i < d->count; i++)
        if (entry(d, i)->used) hashes[n++] = key_hash(d, entry(d, i)->key);
    int64_t j = 0;
    for (int64_t i = 0; i < d->count; i++) {
        if (!entry(d, i)->used) continue;
        if (i != j) memcpy(entry(d, j), entry(d, i), (size_t)d->entry_size);
        j++;
    }
    d->count = j;
    if (d->count >= d->cap / 2 || d->cap == 0) {
        int64_t cap = d->cap ? d->cap * 2 : 8;
        if (cap > INT64_MAX / 4 / d->entry_size) out_of_memory();
        char *e = realloc(d->entries, (size_t)(cap * d->entry_size));
        if (!e) out_of_memory();
        d->entries = e;
        d->cap = cap;
    }
    free(d->index);
    d->index = calloc((size_t)(2 * d->cap), sizeof *d->index);
    if (!d->index) out_of_memory();
    for (int64_t i = 0; i < d->count; i++) *index_free_slot(d, hashes[i]) = i + 1;
    free(hashes);
}

MfoxDict *mfox_dict_new_refs(int64_t value_size, int32_t key_kind, MfoxRefs *value_refs) {
    MfoxDict *d = mfox_alloc(sizeof(MfoxDict), &mfox_class_dict);
    d->value_size = value_size;
    d->entry_size = (int64_t)sizeof(DictEntry) + (value_size + 7) / 8 * 8;
    d->key_kind = key_kind;
    d->value_refs = value_refs;
    if (!value_refs) d->header.counter |= RC_ACYCLIC;
    dict_grow(d);
    return d;
}

MfoxDict *mfox_dict_new_acyclic(int64_t value_size, int32_t key_kind, MfoxRefs *value_refs) {
    MfoxDict *d = mfox_dict_new_refs(value_size, key_kind, value_refs);
    d->header.counter |= RC_ACYCLIC;
    return d;
}

MfoxDict *mfox_dict_new_keyed(int64_t value_size, const MfoxKeyOps *ops, MfoxRefs *value_refs, int32_t acyclic) {
    MfoxDict *d = mfox_dict_new_refs(value_size, MFOX_KEY_CUSTOM, value_refs);
    d->key_ops = ops;
    d->header.counter &= ~RC_ACYCLIC; /* the keys may lead back to it */
    if (acyclic) d->header.counter |= RC_ACYCLIC;
    return d;
}

MfoxDict *mfox_dict_new(int64_t value_size, int32_t key_kind, int32_t counted_values) {
    return mfox_dict_new_refs(value_size, key_kind, counted_values ? one_ref : NULL);
}

void *mfox_dict_find(MfoxDict *d, int64_t key) {
    int64_t *slot = index_slot(d, key);
    return *slot ? entry_value(entry(d, *slot - 1)) : NULL;
}

/* The key as written in mfox, for a message. */
static void key_text(const MfoxDict *d, int64_t key, char *buf, size_t size) {
    switch (d->key_kind) {
    case MFOX_KEY_STR: {
        const MfoxStr *s = (const MfoxStr *)(intptr_t)key;
        snprintf(buf, size, "\"%.*s\"%s", cut_length(s, 60), s->bytes, s->len > 60 ? "…" : "");
        break;
    }
    case MFOX_KEY_CHAR: {
        MfoxStr *c = mfox_str_char((int32_t)key);
        snprintf(buf, size, "'%.*s'", (int)c->len, c->bytes);
        mfox_release(c);
        break;
    }
    case MFOX_KEY_BOOL: snprintf(buf, size, "%s", key ? "true" : "false"); break;
    case MFOX_KEY_CUSTOM: {
        const MfoxClass *c = ((const MfoxHeader *)(intptr_t)key)->cls;
        snprintf(buf, size, "(a %s)", c->name);
        break;
    }
    default: snprintf(buf, size, "%lld", (long long)key); break;
    }
}

void *mfox_dict_get(MfoxDict *d, int64_t key, const char *file, int64_t line, int64_t column) {
    void *v = mfox_dict_find(d, key);
    if (v) return v;
    char k[96], message[160];
    key_text(d, key, k, sizeof k);
    snprintf(message, sizeof message, "key %s not found in the dictionary", k);
    mfox_panic(file, line, column, message);
}

void *mfox_dict_slot(MfoxDict *d, int64_t key, const char *file, int64_t line, int64_t column) {
    dict_changing(d, file, line, column);
    int64_t *slot = index_slot(d, key);
    if (*slot) return entry_value(entry(d, *slot - 1));
    if (d->count == d->cap) {
        dict_grow(d);
        slot = index_slot(d, key);
    }
    DictEntry *e = entry(d, d->count);
    memset(e, 0, (size_t)d->entry_size);
    e->key = key;
    e->used = 1;
    if (counted_keys(d)) mfox_retain((void *)(intptr_t)key);
    *slot = ++d->count;
    d->len++;
    return entry_value(e);
}

bool mfox_dict_remove(MfoxDict *d, int64_t key, const char *file, int64_t line, int64_t column) {
    dict_changing(d, file, line, column);
    int64_t *slot = index_slot(d, key);
    if (!*slot) return false;
    DictEntry *e = entry(d, *slot - 1);
    e->used = 0; /* the slot keeps pointing to it: the probing goes on past it */
    if (counted_keys(d)) mfox_release((void *)(intptr_t)e->key);
    cell_release(d->value_refs, entry_value(e));
    d->len--;
    return true;
}

/* d.clear(): no key left (the capacity stays). A change like the others: it panics from the __eq__
   or the __hash__ of a key (dict_changing), and the length changes for a loop or a conversion to
   text that runs. The entries are emptied first, then released (releasing runs no program code). */
void mfox_dict_clear(MfoxDict *d, const char *file, int64_t line, int64_t column) {
    dict_changing(d, file, line, column);
    int64_t n = d->count;
    d->len = 0;
    d->count = 0;
    memset(d->index, 0, (size_t)(2 * d->cap) * sizeof *d->index);
    for (int64_t i = 0; i < n; i++) {
        DictEntry *e = entry(d, i);
        if (!e->used) continue;
        e->used = 0;
        if (counted_keys(d)) mfox_release((void *)(intptr_t)e->key);
        cell_release(d->value_refs, entry_value(e));
    }
}

/* for (k, v in d) (§6.4): the position of the first entry in use at or after i (-1 at the
   end), its key (widened to an i64) and the address of its value. The loop panics if the length
   changes, so the entries do not move while it runs. */
int64_t mfox_dict_next(MfoxDict *d, int64_t i) {
    while (i < d->count && !entry(d, i)->used) i++;
    return i < d->count ? i : -1;
}

int64_t mfox_dict_key_at(MfoxDict *d, int64_t i) { return entry(d, i)->key; }

void *mfox_dict_value_at(MfoxDict *d, int64_t i) { return entry_value(entry(d, i)); }

MfoxArray *mfox_dict_keys(MfoxDict *d) {
    static const int64_t sizes[] = {8, 8, 4, 1, 1, 8};
    int64_t size = sizes[d->key_kind];
    if (d->key_kind == MFOX_KEY_CUSTOM) {
        /* objects: the keys themselves; tuples: copied out of their boxes, their references retained */
        int64_t boxed = d->key_ops->boxed_size;
        MfoxRefs *refs = boxed ? d->key_ops->refs : one_ref;
        MfoxArray *t = refs && refs[0] > 0 ? mfox_array_new_refs(boxed ? boxed : 8, refs, d->len) : mfox_array_new(boxed, 0, d->len);
        for (int64_t i = 0; i < d->count; i++) {
            DictEntry *e = entry(d, i);
            if (!e->used) continue;
            char *cell = mfox_array_push(t);
            if (!boxed) {
                memcpy(cell, &e->key, 8);
                mfox_retain((void *)(intptr_t)e->key);
                continue;
            }
            memcpy(cell, (char *)(intptr_t)e->key + sizeof(MfoxHeader), (size_t)boxed);
            if (refs)
                for (int64_t k = 1; k <= refs[0]; k++) mfox_retain(*(void **)(cell + refs[k]));
        }
        return t;
    }
    MfoxArray *t = mfox_array_new_acyclic(size, d->key_kind == MFOX_KEY_STR ? one_ref : NULL, d->len);
    for (int64_t i = 0; i < d->count; i++) {
        DictEntry *e = entry(d, i);
        if (!e->used) continue;
        void *cell = mfox_array_push(t);
        memcpy(cell, &e->key, (size_t)size); /* little-endian: the low bytes */
        if (d->key_kind == MFOX_KEY_STR) mfox_retain((void *)(intptr_t)e->key);
    }
    return t;
}

/* ---------- Cycle detector (§15.2) ----------
   Synchronous trial deletion of Bacon and Rajan, freeing as CPython does. The candidates are the
   objects whose counter went down without reaching 0. A pass:
   - marks gray what they reach, subtracting each internal reference (mark);
   - an object whose count stays positive is held from outside: it and all it reaches become black
     again, their counts restored; the others are white (scan);
   - the white objects are garbage: their counts are restored, each one gets +1, their references
     are released and cleared, then they are released normally (free).
   Only objects that may hold a reference back are examined: a str, an array without references,
   a dictionary without counted values, an object without references (refs) and an immortal object
   are never candidates, nor visited.

   Invariant of borrows (§15.2): the compiled code reads a local variable, a parameter or self
   without counting it (codegen.mfox, "borrowed"), but every such borrow is covered by a chain of
   counted references from a counted root: the variable of the caller, or a temporary it owns until
   the call returns. Everything else (fields, cells, globals) is read with +1. So an object still in
   use is always held from outside the subgraph of a pass, and stays black. MFOX_COLLECT_ALWAYS=1
   runs a pass at each new candidate: the tests run this way under ASan (make stress).
   MFOX_COLLECT_EVERY=N, a pass every N candidates, samples the same check on a large program: the
   compiler compiling itself under ASan (make stress-full). */

#define START_THRESHOLD 10000
#define MAX_THRESHOLD 640000

typedef struct {
    MfoxHeader **v;
    int64_t len, cap;
} Stack;

static TLS Stack roots, marking, blacken, garbage;
static TLS int64_t passes;
static TLS int64_t visited;                      /* objects marked gray, over all passes */
static TLS bool collecting;

static void stack_push(Stack *s, MfoxHeader *o) {
    if (s->len == s->cap) {
        int64_t cap = s->cap ? s->cap * 2 : 256;
        MfoxHeader **v = realloc(s->v, (size_t)cap * sizeof *v);
        if (!v) out_of_memory();
        s->v = v;
        s->cap = cap;
    }
    s->v[s->len++] = o;
}

static int64_t count_of(const MfoxHeader *o) { return o->counter & RC_COUNT; }
static int64_t color_of(const MfoxHeader *o) { return o->counter & RC_COLOR; }
static void set_color(MfoxHeader *o, int64_t color) { o->counter = (o->counter & ~RC_COLOR) | color; }

/* A pass starts once the list reaches the threshold (adapted by collect), but never
   inside free_contents (an object half freed is never examined): then at the end of the outermost
   one. */
static void add_candidate(MfoxHeader *o) {
    COUNT(count_candidates);
    o->counter |= RC_BUFFERED;
    stack_push(&roots, o);
    roots_len = roots.len;
    since_pass++;
    if (collect_always || roots_len >= threshold || (collect_every > 0 && since_pass >= collect_every)) {
        if (freeing == 0) collect();
        else collect_pending = true;
    }
}

/* Calls visit on each reference of o that may lead back to it: not null, not immortal (tested
   first), and of a kind that may hold references. */
typedef void (*Visit)(MfoxHeader **slot);

static void each_ref(MfoxRefs *refs, char *base, Visit visit) {
    for (int64_t k = 1; k <= refs[0]; k++) {
        MfoxHeader **slot = (MfoxHeader **)(base + refs[k]);
        MfoxHeader *t = *slot;
        if (t && t->counter > 0 && !(t->counter & RC_ACYCLIC)) visit(slot);      /* immortal first */
    }
}

static void each_child(MfoxHeader *o, Visit visit) {
    const MfoxClass *c = o->cls;
    if (c == &mfox_class_array_refs) {
        MfoxArray *t = (MfoxArray *)o;
        for (int64_t i = 0; i < t->len; i++) each_ref(t->refs, t->cells + i * t->cell_size, visit);
    } else if (c == &mfox_class_dict) {
        MfoxDict *d = (MfoxDict *)o;
        for (int64_t i = 0; i < d->count; i++) {
            DictEntry *e = entry(d, i);
            if (!e->used) continue;
            if (d->key_kind == MFOX_KEY_CUSTOM) {
                MfoxHeader **slot = (MfoxHeader **)&e->key;
                MfoxHeader *k = *slot;
                if (k && k->counter > 0 && !(k->counter & RC_ACYCLIC)) visit(slot);
            }
            if (d->value_refs) each_ref(d->value_refs, entry_value(e), visit);
        }
    } else if (c->refs) {
        each_ref(c->refs, (char *)o, visit);
    }
}

static void mark_visit(MfoxHeader **slot) {
    (*slot)->counter--;
    stack_push(&marking, *slot);
}

static void mark_gray(MfoxHeader *s) {
    stack_push(&marking, s);
    while (marking.len > 0) {
        MfoxHeader *o = marking.v[--marking.len];
        if (color_of(o) == RC_GRAY) continue;
        set_color(o, RC_GRAY);
        visited++;
        each_child(o, mark_visit);
    }
}

static void black_visit(MfoxHeader **slot) {
    MfoxHeader *t = *slot;
    t->counter++;
    if (color_of(t) != RC_BLACK) {
        set_color(t, RC_BLACK);
        stack_push(&blacken, t);
    }
}

static void scan_black(MfoxHeader *s) {
    set_color(s, RC_BLACK);
    stack_push(&blacken, s);
    while (blacken.len > 0) each_child(blacken.v[--blacken.len], black_visit);
}

static void scan_visit(MfoxHeader **slot) { stack_push(&marking, *slot); }

static void scan(MfoxHeader *s) {
    stack_push(&marking, s);
    while (marking.len > 0) {
        MfoxHeader *o = marking.v[--marking.len];
        if (color_of(o) != RC_GRAY) continue;
        if (count_of(o) > 0) {
            scan_black(o);
        } else {
            set_color(o, RC_WHITE);
            each_child(o, scan_visit);
        }
    }
}

static void gather_visit(MfoxHeader **slot) { stack_push(&marking, *slot); }

/* The white objects reached from s go to the garbage, marked RC_BUFFERED: while they are freed,
   none of them becomes a candidate again. */
static void gather_white(MfoxHeader *s) {
    stack_push(&marking, s);
    while (marking.len > 0) {
        MfoxHeader *o = marking.v[--marking.len];
        if (color_of(o) != RC_WHITE || (o->counter & RC_BUFFERED)) continue;
        o->counter |= RC_BUFFERED;
        stack_push(&garbage, o);
        each_child(o, gather_visit);
    }
}

static void restore_visit(MfoxHeader **slot) { (*slot)->counter++; }

static void clear_visit(MfoxHeader **slot) {
    MfoxHeader *t = *slot;
    *slot = NULL;
    mfox_release(t);
}

static void collect(void) {
    if (collecting) return;
    collecting = true;
    collect_pending = false;
    since_pass = 0;
    passes++;
    /* The list is taken whole: the objects that become candidates during the pass go to a new one. */
    Stack work = roots;
    roots = (Stack){NULL, 0, 0};
    roots_len = 0;
    int64_t n = 0;
    for (int64_t i = 0; i < work.len; i++) {
        MfoxHeader *o = work.v[i];
        if (count_of(o) == 0) {
            free(o);                      /* contents already freed when its count reached 0 */
        } else {
            o->counter &= ~RC_BUFFERED;
            work.v[n++] = o;
        }
    }
    work.len = n;
    for (int64_t i = 0; i < work.len; i++)
        if (color_of(work.v[i]) != RC_GRAY) mark_gray(work.v[i]);
    for (int64_t i = 0; i < work.len; i++) scan(work.v[i]);
    for (int64_t i = 0; i < work.len; i++) gather_white(work.v[i]);
    free(work.v);

    /* Freeing: the counts become true again (the references from the garbage are added back),
       each object is held by +1 while the references are released and cleared, then released. */
    int64_t freed = garbage.len;
    for (int64_t i = 0; i < garbage.len; i++) each_child(garbage.v[i], restore_visit);
    for (int64_t i = 0; i < garbage.len; i++) garbage.v[i]->counter++;
    for (int64_t i = 0; i < garbage.len; i++) each_child(garbage.v[i], clear_visit);
    for (int64_t i = 0; i < garbage.len; i++) {
        MfoxHeader *o = garbage.v[i];
        o->counter &= RC_COUNT;           /* black, out of the garbage: 1 (it was not RC_ACYCLIC) */
        mfox_release(o);
    }
    garbage.len = 0;

    /* The threshold goes up when a pass frees little (such a pass walks the objects in use, for
       nothing), down when it frees a lot. Its ceiling follows the objects that survived the pass: a
       pass walks at most the objects reachable from its candidates, so with at least as many
       candidates as survivors its cost, spread over them, stays bounded, and a large graph in use
       is built and walked in linear time. Garbage that piles up meanwhile makes the next pass free
       a lot, and the threshold comes back down. Survivors rather than live objects: dead cycles
       never count, otherwise cycles of several objects would raise the threshold as fast as they
       add candidates, and no pass would ever start. */
    if (freed * 8 < n) {
        int64_t ceiling = live_objects > MAX_THRESHOLD ? live_objects : MAX_THRESHOLD;
        threshold *= 4;
        if (threshold > ceiling) threshold = ceiling;
    } else if (freed * 2 > n && threshold > START_THRESHOLD) {
        threshold /= 2;
    }
    collect_pending = false;
    collecting = false;
}

void mfox_collect(void) {
    if (freeing == 0) collect();
}

int64_t mfox_collect_threshold(void) { return threshold; }
int64_t mfox_collect_passes(void) { return passes; }
int64_t mfox_collect_visited(void) { return visited; }

/* MFOX_COLLECT_AT_EXIT=1 (make asan): passes at the end of the program, so that the leak check
   only reports what the detector misses. Without it, the exit stays fast. */
static void collect_at_exit(void) {
    for (int k = 0; k < 8 && roots.len > 0; k++) collect();
    free(marking.v);
    free(blacken.v);
    free(garbage.v);
    marking = blacken = garbage = (Stack){NULL, 0, 0};
    if (roots.len == 0) {
        free(roots.v);
        roots = (Stack){NULL, 0, 0};
    }
}

static void collect_setup(void) {
    threshold = START_THRESHOLD;
    const char *always = getenv("MFOX_COLLECT_ALWAYS");
    collect_always = always && strcmp(always, "1") == 0;
    const char *every = getenv("MFOX_COLLECT_EVERY");
    if (every) collect_every = strtoll(every, NULL, 10);
    const char *at_exit = getenv("MFOX_COLLECT_AT_EXIT");
    if (at_exit && strcmp(at_exit, "1") == 0) atexit(collect_at_exit);
#ifdef MFOX_COUNT
    atexit(print_counts);
#endif
}

/* ---------- Stack overflow ---------- */

/* A recursion too deep for the stack panics (§11.4): "panic: stack overflow", code 101, without a
   place (the stack is not walked). The handler of SIGSEGV runs on a stack of its own, and calls it
   an overflow only when the faulting address lies within the stack's limit below the top of the
   stack (plus a margin for the guard page): any other fault goes to the handler there was before
   (the default, or the one of a sanitizer), so a real memory error is never hidden. */

static TLS char *stack_top;                      /* an address near the top of the main stack */
static TLS uintptr_t stack_limit;                /* the limit of the stack (RLIMIT_STACK) */
static struct sigaction previous_segv;
static TLS char overflow_message[512] = "panic: stack overflow\n";   /* written ahead: the handler only writes */
static int overflow_fd = 2;                      /* standard output in the process of a test (§16.5) */

static void on_segv(int sig, siginfo_t *info, void *context) {
    uintptr_t at = (uintptr_t)info->si_addr, top = (uintptr_t)stack_top;
    if (at < top && top - at <= stack_limit + (UINTMAX_C(1) << 20)) {
        term_restore();
        fflush(stdout);
        if (write(overflow_fd, overflow_message, strlen(overflow_message)) < 0) {}
        _Exit(MFOX_PANIC_CODE);
    }
    if (previous_segv.sa_flags & SA_SIGINFO) {
        previous_segv.sa_sigaction(sig, info, context);
    } else {
        sigaction(SIGSEGV, &previous_segv, NULL);  /* the fault happens again, handled as before */
    }
}

static void stack_guard_setup(char *top) {
    static char alternate[1 << 16];
    struct rlimit r;
    if (getrlimit(RLIMIT_STACK, &r) != 0) return;
    stack_top = top;
    stack_limit = r.rlim_cur == RLIM_INFINITY ? (uintptr_t)1 << 36 : (uintptr_t)r.rlim_cur;
    stack_t ss = {.ss_sp = alternate, .ss_size = sizeof alternate, .ss_flags = 0};
    if (sigaltstack(&ss, NULL) != 0) return;
    struct sigaction a;
    memset(&a, 0, sizeof a);
    a.sa_sigaction = on_segv;
    a.sa_flags = SA_SIGINFO | SA_ONSTACK;
    sigemptyset(&a.sa_mask);
    sigaction(SIGSEGV, &a, &previous_segv);
}

/* ---------- Arguments and input/output: the C part of the io module (lib/io.mfox) ---------- */

static int32_t arg_count;
static char **arguments;
static struct timespec program_start; /* time.elapsed() counts from here */

/* Called by main before anything: the arguments, the cycle detector, the start of the program. */
void mfox_set_args(int32_t argc, char **argv) {
    clock_gettime(CLOCK_MONOTONIC, &program_start);
    arg_count = argc;
    arguments = argv;
    /* io.args() gives str: each invalid byte becomes U+FFFD (§4.2); the copies live as long as the program */
    for (int32_t i = 0; i < argc; i++) {
        char *fixed = cstr_lossy(argv[i]);
        if (fixed) arguments[i] = fixed;
    }
    stack_guard_setup(__builtin_frame_address(0));      /* not a local: ASan may move it off the stack */
    collect_setup();
}

int64_t mfox_io_arg_count(void) { return arg_count; }

const char *mfox_io_arg(int64_t i) { return i >= 0 && i < arg_count ? arguments[i] : ""; }

/* Writes the bytes then a newline as one piece: the lines of two threads never mix (§13.5). */
void mfox_io_put_line(void *stream, const char *bytes, int64_t n) {
    FILE *f = stream;
    flockfile(f);
    fwrite(bytes, 1, (size_t)n, f);
    putc_unlocked('\n', f);
    funlockfile(f);
}

void *mfox_io_stream(int32_t n) { return n == 0 ? (void *)stdin : n == 1 ? (void *)stdout : (void *)stderr; }

/* Text read by mfox_io_read_all and mfox_io_read_line: kept until the next read (mfox copies it
   right away into a str). A cstr cannot hold a NUL byte: the text is handed over in parts, the
   pieces between its NUL bytes, which io.mfox puts back together (a str may hold NUL, A.2). */
static TLS char *read_buffer;
static TLS int64_t *read_parts;   /* offset of each part in read_buffer */
static TLS int64_t read_part_count, read_part_cap;
static TLS int io_errno; /* errno of the last failed read */
/* The offset of the first invalid UTF-8 byte of the text read (§4.2), in read_buffer; -1: valid. */
static TLS int64_t read_bad = -1;
/* Lines read so far from standard input, by io.read_line() and io.stdin() together. */
static int64_t stdin_lines;

/* The longest line read by read_line and for (line in …) from a connection, a pipe or a device
   (§13.3, §13.6): past it, an error, kept (the stream is not read any further). A line without
   '\n' would otherwise make the memory grow without end. A regular file is not limited. */
#define LINE_LIMIT (1024 * 1024)
/* The "errno" of that error, in io_errno and in the error kept by a connection. */
#define LINE_TOO_LONG (-1)
static const char line_too_long[] = "line longer than 1 MiB";
/* Standard input met a line longer than LINE_LIMIT: io.read_line() and io.stdin() return the error. */
static bool stdin_too_long;

/* "path: reason" for the last error (errno, or that of a read). */
/* The kind of the last error of a file operation, as the number of a FileProblem of io (§11.6):
   NotFound, PermissionDenied, AlreadyExists, NotADirectory, IsADirectory, NotEmpty, (InvalidUtf8,
   given by io itself), Other. To be read before
   mfox_io_error, which forgets it. */
int64_t mfox_io_problem(void) {
    switch (io_errno ? io_errno : errno) {
    case ENOENT: return 0;
    case EACCES: case EPERM: return 1;
    case EEXIST: return 2;
    case ENOTDIR: return 3;
    case EISDIR: return 4;
    case ENOTEMPTY: return 5;
    case EILSEQ: return 6;
    default: return 7;
    }
}

static TLS char *io_message;         /* the text of mfox_io_error, kept until the next one */
static TLS char *net_text;           /* the text of the last mfox_net_failure or mfox_net_message */
static TLS unsigned char *net_bytes; /* the bytes of the last mfox_net_read */
static TLS int64_t net_bytes_len;
static TLS size_t io_message_cap;

const char *mfox_io_error(const char *path) {
    int e = io_errno ? io_errno : errno;
    io_errno = 0;
    const char *reason;
    switch (e) {
    case ENOENT: reason = "file not found"; break;
    case EACCES: reason = "permission denied"; break;
    case EISDIR: reason = "is a directory"; break;
    case ENOTDIR: reason = "a component of the path is not a directory"; break;
    case EEXIST: reason = "already exists"; break;
    case ENOTEMPTY: reason = "the directory is not empty"; break;
    case EXDEV: reason = "on another file system: it cannot be moved by a rename: copy it, then remove it"; break;
    case ENOSPC: reason = "no space left on device"; break;
    case EMFILE: reason = "too many open files"; break;
    case ENFILE: reason = "too many open files in the system"; break;
    case LINE_TOO_LONG: reason = line_too_long; break;
    default: reason = strerror(e); break;
    }
    /* no length limit: the path can be long */
    size_t size = strlen(path) + strlen(reason) + 3;
    if (size > io_message_cap) {
        free(io_message);
        io_message = malloc(size);
        if (!io_message) out_of_memory();
        io_message_cap = size;
    }
    snprintf(io_message, size, "%s: %s", path, reason);
    return io_message;
}

static void buf_push_byte(char **t, size_t *n, size_t *cap, char c) {
    if (*n + 1 >= *cap) {
        *cap = *cap ? *cap * 2 : 256;
        char *new_ = realloc(*t, *cap);
        if (!new_) out_of_memory();
        *t = new_;
    }
    (*t)[(*n)++] = c;
}

/* Checks the text read: read_bad. ASCII goes 8 bytes at a time. */
static void check_read(const char *t, size_t n) {
    const unsigned char *b = (const unsigned char *)t;
    int64_t end = (int64_t)n, i = 0;
    read_bad = -1;
    while (i < end) {
        if (i + 8 <= end) {
            uint64_t w;
            memcpy(&w, b + i, 8);
            if ((w & 0x8080808080808080ULL) == 0) {
                i += 8;
                continue;
            }
        }
        unsigned char c = b[i];
        if (c < 0x80) {
            i++;
            continue;
        }
        /* the rules of utf8_decode, without the code point: no overlong form, no surrogate,
           nothing past U+10FFFF */
        int64_t length = c >= 0xC2 && c < 0xE0 ? 2 : c >= 0xE0 && c < 0xF0 ? 3 : c >= 0xF0 && c < 0xF5 ? 4 : 0;
        bool ok = length > 0 && i + length <= end;
        for (int64_t k = 1; ok && k < length; k++) ok = (b[i + k] & 0xC0) == 0x80;
        if (ok && c == 0xE0) ok = b[i + 1] >= 0xA0;
        if (ok && c == 0xED) ok = b[i + 1] < 0xA0;
        if (ok && c == 0xF0) ok = b[i + 1] >= 0x90;
        if (ok && c == 0xF4) ok = b[i + 1] < 0x90;
        if (!ok) {
            read_bad = i;
            return;
        }
        i += length;
    }
}

/* The number of '\n' in the n bytes at t. */
static int64_t count_newlines(const char *t, int64_t n) {
    int64_t count = 0;
    for (const char *p = t, *end = t + n; (p = memchr(p, '\n', (size_t)(end - p))) != NULL; p++) count++;
    return count;
}

/* The first invalid byte of the text read, in its line (-1: valid); then the line it is in,
   counted from 0 in the text. Computed only when asked: after an error. */
int64_t mfox_io_bad_byte(void) {
    if (read_bad < 0) return -1;
    int64_t start = read_bad;
    while (start > 0 && read_buffer[start - 1] != '\n') start--;
    return read_bad - start;
}
int64_t mfox_io_bad_line(void) { return read_bad < 0 ? 0 : count_newlines(read_buffer, read_bad); }

/* Keeps t (n bytes, followed by a 0) as the text read, cut at its NUL bytes; returns the number
   of parts. The text is checked (check_read). */
static int64_t keep_read(char *t, size_t n) {
    check_read(t, n);
    free(read_buffer);
    read_buffer = t;
    read_part_count = 0;
    for (size_t start = 0;;) {
        if (read_part_count == read_part_cap) {
            read_part_cap = read_part_cap ? read_part_cap * 2 : 8;
            int64_t *p = realloc(read_parts, (size_t)read_part_cap * sizeof *p);
            if (!p) out_of_memory();
            read_parts = p;
        }
        read_parts[read_part_count++] = (int64_t)start;
        char *z = memchr(t + start, 0, n - start);
        if (!z) return read_part_count;
        start = (size_t)(z - t) + 1;
    }
}

const char *mfox_io_part(int64_t i) { return i >= 0 && i < read_part_count ? read_buffer + read_parts[i] : ""; }

/* ---------- Open files: io.Reader and io.Writer (§13.3) ----------
   The C part of an open file, held by the object (its field __file) and freed with it by
   mfox_file_drop, which the compiler calls when the object is freed (a destructor reserved to the
   runtime). Writes are buffered by stdio; the first write error is kept (like bufio in Go) and
   returned by flush and close. */
typedef struct {
    FILE *stream;
    char *path;            /* a copy, for the messages */
    const char *at_file;   /* where it was opened: the place of an implicit close that fails */
    int64_t at_line, at_column;
    int error;             /* the first write error (an errno), 0: none */
    bool closed;
    bool standard;         /* stdin, stdout, stderr: never really closed */
    int64_t lines;         /* lines read so far (for stdin: stdin_lines) */
    bool limited;          /* not a regular file (a pipe, a device…): its lines are limited (LINE_LIMIT) */
    bool too_long;         /* it met a longer line: each read returns that error */
} MfoxFile;

/* The count of the lines read from f: shared by io.read_line() and io.stdin() for standard input. */
static int64_t *file_lines(MfoxFile *f) { return f->standard && f->stream == stdin ? &stdin_lines : &f->lines; }

/* The lines read so far from file, and from standard input by io.read_line(). */
int64_t mfox_file_lines(void *file) { return *file_lines(file); }
int64_t mfox_io_stdin_lines(void) { return stdin_lines; }

/* A stream that is not a regular file: a pipe, a device, a socket… (no end is promised). */
static bool stream_limited(FILE *stream) {
    struct stat st;
    return fstat(fileno(stream), &st) != 0 || !S_ISREG(st.st_mode);
}

/* The flag of "a line was too long" for f (standard input: shared with io.read_line()). */
static bool *file_too_long(MfoxFile *f) { return f->standard && f->stream == stdin ? &stdin_too_long : &f->too_long; }

/* A line of a limited stream, at most LINE_LIMIT bytes without its '\n' (nor "\r\n"): its number
   of parts; -1 at the end; -2 on a read error, or for a longer line (LINE_TOO_LONG, kept by the
   caller). Read byte by byte under the lock of the stream: nothing more than the line is taken. */
static int64_t limited_line(FILE *stream) {
    char *t = NULL;
    size_t n = 0, cap = 0;
    int c, got = 0;
    errno = 0;
    flockfile(stream);
    while ((c = getc_unlocked(stream)) != EOF) {
        got = 1;
        if (c == '\n') break;
        if (n > LINE_LIMIT) {    /* one more byte than the limit: it may be the '\r' of "\r\n" */
            funlockfile(stream);
            free(t);
            io_errno = LINE_TOO_LONG;
            return -2;
        }
        buf_push_byte(&t, &n, &cap, (char)c);
    }
    bool failed = c == EOF && ferror(stream);
    if (failed) {
        io_errno = errno ? errno : EIO;
        clearerr(stream);
    }
    funlockfile(stream);
    if (failed) {
        free(t);
        return -2;
    }
    if (n > 0 && t[n - 1] == '\r') n--;
    if (n > LINE_LIMIT) {
        free(t);
        io_errno = LINE_TOO_LONG;
        return -2;
    }
    if (!got) {
        free(t);
        return -1;
    }
    buf_push_byte(&t, &n, &cap, 0);
    n--;
    return keep_read(t, n);
}

static MfoxFile *file_new(FILE *stream, const char *path, bool standard) {
    MfoxFile *f = calloc(1, sizeof *f);
    if (!f) out_of_memory();
    f->stream = stream;
    f->limited = stream_limited(stream);
    f->path = strdup(path);
    if (!f->path) out_of_memory();
    f->standard = standard;
    return f;
}

/* Opens path (mode 0: read, 1: write, emptied or created, 2: append, created if missing); the
   caller's place is passed by the compiler (§11.4). NULL: impossible (see mfox_io_error). */
void *mfox_file_open(const char *path, int32_t mode, const char *file, int64_t line, int64_t column) {
    FILE *stream = fopen(path, mode == 0 ? "rbe" : mode == 1 ? "wbe" : "abe");   /* e: O_CLOEXEC */
    if (!stream) return NULL;
    if (mode == 0) {              /* fopen opens a directory for reading: reading it would fail later */
        struct stat st;
        if (fstat(fileno(stream), &st) == 0 && S_ISDIR(st.st_mode)) {
            fclose(stream);
            errno = EISDIR;
            return NULL;
        }
    }
    MfoxFile *f = file_new(stream, path, false);
    f->at_file = file;
    f->at_line = line;
    f->at_column = column;
    return f;
}

/* The place where f was opened (NULL for a standard stream): the place of a read through
   Iterable[str] (§9.8), whose caller's place is not known. */
const char *mfox_file_at_file(void *file) { return ((MfoxFile *)file)->at_file; }
int64_t mfox_file_at_line(void *file) { return ((MfoxFile *)file)->at_line; }
int64_t mfox_file_at_column(void *file) { return ((MfoxFile *)file)->at_column; }

/* The standard streams (0: stdin, 1: stdout, 2: stderr), made once by io.stdin() and its kin. */
void *mfox_file_standard(int32_t n) {
    static const char *names[3] = {"standard input", "standard output", "standard error"};
    return file_new(n == 0 ? stdin : n == 1 ? stdout : stderr, names[n], true);
}

int32_t mfox_file_closed(void *file) { return ((MfoxFile *)file)->closed; }

const char *mfox_file_path(void *file) { return ((MfoxFile *)file)->path; }

/* Its name at the start of an invalid UTF-8 message: "stdin" for standard input, else its path. */
const char *mfox_file_name(void *file) {
    MfoxFile *f = file;
    return f->standard && f->stream == stdin ? "stdin" : f->path;
}

/* A line, without its "\n" (nor "\r\n"): its number of parts (mfox_io_part), -1 at the end, -2 on
   a read error (see mfox_io_error). */
int64_t mfox_file_read_line(void *file) {
    MfoxFile *f = file;
    bool *too_long = file_too_long(f);
    if (*too_long) {
        io_errno = LINE_TOO_LONG;
        return -2;
    }
    if (f->limited) {
        int64_t parts = limited_line(f->stream);
        if (parts == -2 && io_errno == LINE_TOO_LONG) *too_long = true;
        if (parts >= 0) (*file_lines(f))++;
        return parts;
    }
    char *line = NULL;
    size_t cap = 0;
    errno = 0;
    ssize_t n = getline(&line, &cap, f->stream);
    if (n < 0) {
        free(line);
        if (ferror(f->stream)) {
            io_errno = errno ? errno : EIO;
            clearerr(f->stream);
            return -2;
        }
        return -1;
    }
    if (n > 0 && line[n - 1] == '\n') n--;
    if (n > 0 && line[n - 1] == '\r') n--;
    line[n] = 0;
    (*file_lines(f))++;
    return keep_read(line, (size_t)n);
}

/* All the rest: its number of parts, -1 on a read error. */
int64_t mfox_file_read_all(void *file) {
    MfoxFile *f = file;
    if (*file_too_long(f)) {
        io_errno = LINE_TOO_LONG;
        return -1;
    }
    int64_t parts = mfox_io_read_all(f->stream);
    if (parts >= 0) {
        int64_t n = (int64_t)strlen(read_buffer + read_parts[parts - 1]) + read_parts[parts - 1];
        *file_lines(f) += count_newlines(read_buffer, n) + (n > 0 && read_buffer[n - 1] != '\n');
    }
    return parts;
}

/* At most max bytes (max >= 1; fewer only at the end): their number of parts, -1 at the end, -2
   on a read error. Not checked: bytes. */
int64_t mfox_file_read_bytes(void *file, int64_t max) {
    MfoxFile *f = file;
    if (*file_too_long(f)) {
        io_errno = LINE_TOO_LONG;
        return -2;
    }
    char *t = malloc((size_t)max + 1);
    if (!t) out_of_memory();
    errno = 0;
    size_t got = fread(t, 1, (size_t)max, f->stream);
    if (got == 0) {
        free(t);
        if (ferror(f->stream)) {
            io_errno = errno ? errno : EIO;
            clearerr(f->stream);
            return -2;
        }
        return -1;
    }
    t[got] = 0;
    return keep_read(t, got);
}

/* Writes n bytes; after a first error, nothing more (it is kept for flush and close). */
void mfox_file_put(void *file, const char *bytes, int64_t n) {
    MfoxFile *f = file;
    if (f->error || n == 0) return;
    if (fwrite(bytes, 1, (size_t)n, f->stream) != (size_t)n) f->error = errno ? errno : EIO;
}

/* Writes one byte (w.write_bytes); after a first error, nothing more. */
void mfox_file_put_byte(void *file, uint8_t b) {
    char x = (char)b;
    mfox_file_put(file, &x, 1);
}

/* The first write error, 0 if none; errno is set to it for mfox_io_error. */
static int32_t file_status(MfoxFile *f) {
    if (!f->error) return 0;
    io_errno = f->error;
    return -1;
}

/* Empties the buffer: 0, or -1 with the first write error kept since the opening. */
int32_t mfox_file_flush(void *file) {
    MfoxFile *f = file;
    if (!f->error && fflush(f->stream) != 0) f->error = errno ? errno : EIO;
    return file_status(f);
}

/* Closes: 0, or -1 with the first write or close error. A second close does nothing; a standard
   stream is only flushed. */
int32_t mfox_file_close(void *file) {
    MfoxFile *f = file;
    if (f->closed) return 0;
    if (f->standard) return mfox_file_flush(f);
    if (!f->error && fflush(f->stream) != 0) f->error = errno ? errno : EIO;
    if (fclose(f->stream) != 0 && !f->error) f->error = errno ? errno : EIO;
    f->stream = NULL;
    f->closed = true;
    return file_status(f);
}

/* The object that holds the file is freed: an implicit close, which panics if it fails, at the
   place where the file was opened (§13.3). */
void mfox_file_drop(void *file) {
    MfoxFile *f = file;
    if (!f) return;
    if (!f->closed && !f->standard && mfox_file_close(f) != 0) {
        io_errno = 0;
        const char *reason = f->error == ENOSPC ? "no space left on device" : strerror(f->error);
        size_t size = strlen(f->path) + strlen(reason) + 32;
        char *message = malloc(size);
        if (!message) out_of_memory();
        snprintf(message, size, "%s could not be closed: %s", f->path, reason);
        mfox_panic(f->at_file, f->at_line, f->at_column, message);
    }
    if (f->standard) return;      /* never freed: io.stdin() and its kin keep it */
    free(f->path);
    free(f);
}

/* The whole contents of the stream: its number of parts, or -1 (read error). */
int64_t mfox_io_read_all(void *stream) {
    char *t = NULL;
    size_t n = 0, cap = 0;
    char chunk[65536];
    size_t got;
    while ((got = fread(chunk, 1, sizeof chunk, stream)) > 0) {
        if (n + got + 1 > cap) {
            while (n + got + 1 > cap) cap = cap ? cap * 2 : sizeof chunk;
            char *new_ = realloc(t, cap);
            if (!new_) out_of_memory();
            t = new_;
        }
        memcpy(t + n, chunk, got);
        n += got;
    }
    buf_push_byte(&t, &n, &cap, 0);
    n--;
    if (ferror(stream)) {
        io_errno = errno ? errno : EIO;
        free(t);
        return -1;
    }
    return keep_read(t, n);
}

/* A line of the stream, without its "\n" (nor "\r\n"): its number of parts, or -1 at the end of
   the stream; -2 for a line longer than LINE_LIMIT, when the stream is not a regular file (kept:
   the next reads return it too). */
int64_t mfox_io_read_line(void *stream) {
    if (stream == stdin && stdin_too_long) {
        io_errno = LINE_TOO_LONG;
        return -2;
    }
    if (stream_limited(stream)) {
        int64_t parts = limited_line(stream);
        if (parts == -2) {
            if (io_errno != LINE_TOO_LONG) return -1;    /* a read error: the end, as before */
            if (stream == stdin) stdin_too_long = true;
            return -2;
        }
        if (parts >= 0 && stream == stdin) stdin_lines++;
        return parts;
    }
    char *t = NULL;
    size_t n = 0, cap = 0;
    int c, got = 0;
    while ((c = fgetc(stream)) != EOF) {
        got = 1;
        if (c == '\n') break;
        buf_push_byte(&t, &n, &cap, (char)c);
    }
    if (n > 0 && t[n - 1] == '\r') n--;
    buf_push_byte(&t, &n, &cap, 0);
    n--;
    if (!got) {
        free(t);
        return -1;
    }
    if (stream == stdin) stdin_lines++;
    return keep_read(t, n);
}

/* ---------- The C part of the os module (lib/os.mfox, §13.1) ---------- */

bool mfox_os_exists(const char *path) { return access(path, F_OK) == 0; }

/* A directory, a regular file (after following symbolic links). */
bool mfox_os_is_dir(const char *path) {
    struct stat st;
    return stat(path, &st) == 0 && S_ISDIR(st.st_mode);
}

bool mfox_os_is_file(const char *path) {
    struct stat st;
    return stat(path, &st) == 0 && S_ISREG(st.st_mode);
}

/* mkdir of one directory, which may already exist as a directory: 0, otherwise -1 (errno). */
static int make_one_dir(const char *path) {
    if (mkdir(path, 0777) == 0) return 0;
    int e = errno;
    struct stat st;
    if (e == EEXIST && stat(path, &st) == 0 && S_ISDIR(st.st_mode)) return 0;
    errno = e;
    return -1;
}

/* os.make_dir: creates the directory and its missing parents; no error if it exists as a directory.
   0, otherwise -1 (errno: EEXIST if the path is a file, ENOTDIR if a parent is one). */
int32_t mfox_os_make_dir(const char *path) {
    size_t n = strlen(path);
    char *p = malloc(n + 1);
    if (!p) out_of_memory();
    memcpy(p, path, n + 1);
    int r = 0;
    for (size_t i = 1; i < n && r == 0; i++) {
        if (p[i] != '/' || p[i - 1] == '/') continue;
        p[i] = 0;
        r = make_one_dir(p);
        if (r != 0 && errno == EEXIST) errno = ENOTDIR;     /* a parent is a file */
        p[i] = '/';
    }
    if (r == 0) r = make_one_dir(p);
    int e = errno;
    free(p);
    errno = e;
    return r;
}

/* os.list_dir: the names of the directory, without . and .., sorted byte by byte; read one by one
   with mfox_os_dir_name. The count, -1 on error (errno). */
static TLS char **dir_names;
static TLS int64_t dir_name_count;
static TLS char *dir_bad;          /* a name or a path that is not valid UTF-8, each invalid byte as U+FFFD */

/* The name of the directory that is not valid UTF-8, after mfox_os_list_dir returned -2; the path,
   after mfox_os_realpath failed with EILSEQ. */
const char *mfox_os_dir_bad(void) { return dir_bad ? dir_bad : ""; }

static int compare_names(const void *a, const void *b) {
    return strcmp(*(char *const *)a, *(char *const *)b);
}

int64_t mfox_os_list_dir(const char *path) {
    for (int64_t i = 0; i < dir_name_count; i++) free(dir_names[i]);
    free(dir_names);
    dir_names = NULL;
    dir_name_count = 0;
    DIR *d = opendir(path);
    if (!d) return -1;
    int64_t cap = 0;
    struct dirent *entry;
    errno = 0;
    while ((entry = readdir(d)) != NULL) {
        const char *name = entry->d_name;
        if (strcmp(name, ".") == 0 || strcmp(name, "..") == 0) continue;
        if (dir_name_count == cap) {
            cap = cap ? cap * 2 : 16;
            char **t = realloc(dir_names, (size_t)cap * sizeof *t);
            if (!t) out_of_memory();
            dir_names = t;
        }
        size_t k = strlen(name);
        char *copy = malloc(k + 1);
        if (!copy) out_of_memory();
        memcpy(copy, name, k + 1);
        dir_names[dir_name_count++] = copy;
        errno = 0;
    }
    int e = errno;
    closedir(d);
    if (e != 0) {
        errno = e;
        return -1;
    }
    if (dir_name_count > 1) qsort(dir_names, (size_t)dir_name_count, sizeof *dir_names, compare_names);
    /* a str is valid UTF-8 (§4.2): the first name that is not, in order, is reported (-2) */
    for (int64_t i = 0; i < dir_name_count; i++) {
        char *fixed = cstr_lossy(dir_names[i]);
        if (fixed) {
            free(dir_bad);
            dir_bad = fixed;
            return -2;
        }
    }
    return dir_name_count;
}

const char *mfox_os_dir_name(int64_t i) { return dir_names[i]; }

/* A new private directory (mode 0700, unpredictable name) in `dir`: its path, in a buffer of the
   runtime (the caller copies it into a str), or NULL (mfox_io_error gives the reason). */
static TLS char *temp_path;

const char *mfox_os_make_temp_dir(const char *dir) {
    free(temp_path);
    char *path;
    size_t n = strlen(dir) + sizeof "/tmp-XXXXXX";
    path = temp_path = malloc(n);
    if (!path) out_of_memory();
    snprintf(path, n, "%s/tmp-XXXXXX", dir);
    if (!mkdtemp(path)) {
        io_errno = errno;
        return NULL;
    }
    return path;
}

/* The resolved path, in a buffer of the runtime (the caller copies it into a str), or NULL. No
   memory is left to free. */
/* os.real_path: the absolute path, or NULL with errno set. A str is valid UTF-8 (§4.2): a path
   whose names are not gives NULL with errno EILSEQ (FileProblem.InvalidUtf8), the path with each
   invalid byte as U+FFFD kept for mfox_os_dir_bad. */
const char *mfox_os_realpath(const char *path) {
    static TLS char resolved[PATH_MAX];
    io_errno = 0;
    if (!realpath(path, resolved)) return NULL;
    char *fixed = cstr_lossy(resolved);
    if (fixed) {
        free(dir_bad);
        dir_bad = fixed;
        errno = EILSEQ;
        return NULL;
    }
    return resolved;
}

/* os.getenv: the value, each invalid byte as U+FFFD (§4.2), or NULL if it is not set. */
const char *mfox_os_getenv(const char *name) {
    static TLS char *fixed;
    const char *v = getenv(name);
    if (!v) return NULL;
    free(fixed);
    fixed = cstr_lossy(v);
    return fixed ? fixed : v;
}

/* os.run: the arguments are given one by one (an extern takes no array), then the program is
   started without a shell (posix_spawnp looks it up in PATH) and waited for. */
typedef struct {
    char **argv;
    size_t n, cap;
} Command;

void *mfox_os_command_new(void) {
    Command *c = calloc(1, sizeof *c);
    if (!c) out_of_memory();
    return c;
}

void mfox_os_command_arg(void *command, const char *arg) {
    Command *c = command;
    if (c->n + 2 > c->cap) {
        c->cap = c->cap ? c->cap * 2 : 8;
        char **argv = realloc(c->argv, c->cap * sizeof *argv);
        if (!argv) out_of_memory();
        c->argv = argv;
    }
    char *copy = strdup(arg);
    if (!copy) out_of_memory();
    c->argv[c->n++] = copy;
    c->argv[c->n] = NULL;
}

/* Runs `program` (looked up in PATH if its name has no '/') with the arguments of the command (the
   first one is its argv[0]), and frees the command. Returns the exit code of the program (128 + n
   if it was stopped by signal n), or -1 if it could not be started: mfox_io_error then gives the
   reason. */
int64_t mfox_os_command_run_as(void *command, const char *program) {
    Command *c = command;
    int64_t code = -1;
    pid_t pid;
    fflush(NULL); /* what the program writes comes after what was written before */
    int e = posix_spawnp(&pid, program, NULL, NULL, c->argv, environ);
    if (e == 0) {
        int status;
        while (waitpid(pid, &status, 0) < 0) {
            if (errno != EINTR) {
                e = errno;
                break;
            }
        }
        if (e == 0) {
            if (WIFEXITED(status)) code = WEXITSTATUS(status);
            else if (WIFSIGNALED(status)) code = 128 + WTERMSIG(status);
        }
    }
    if (e != 0) io_errno = e;
    for (size_t k = 0; k < c->n; k++) free(c->argv[k]);
    free(c->argv);
    free(c);
    return code;
}

/* ---------- time (§13.3) */

double mfox_time_now(void) {
    struct timespec ts;
    clock_gettime(CLOCK_REALTIME, &ts);
    return (double)ts.tv_sec + (double)ts.tv_nsec / 1e9;
}

/* Seconds since the start of the program, on a monotonic clock: it never goes back, even if the
   date of the system is changed. */
double mfox_time_elapsed(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)(ts.tv_sec - program_start.tv_sec) + (double)(ts.tv_nsec - program_start.tv_nsec) / 1e9;
}

/* Waits `seconds` (> 0; INF waits forever), again after a signal that interrupts the wait. */
void mfox_time_sleep(double seconds) {
    const double step = 1e9;            /* beyond 31 years, a wait of 31 years, again and again */
    while (seconds > 0) {
        double now = seconds < step ? seconds : step;
        struct timespec wait;
        wait.tv_sec = (time_t)now;
        wait.tv_nsec = (long)((now - (double)wait.tv_sec) * 1e9);
        if (wait.tv_nsec > 999999999) wait.tv_nsec = 999999999;
        if (wait.tv_sec == 0 && wait.tv_nsec == 0) return;   /* under a nanosecond */
        struct timespec rest;
        while (nanosleep(&wait, &rest) != 0 && errno == EINTR) wait = rest;
        if (seconds != INFINITY) seconds -= now;
    }
}

/* ---------- random (§13.3): xoshiro256** (Blackman and Vigna). Not for security.

   FROZEN: after random.seed(n), int_between, float_between, chance, choice and shuffle give the
   same draws from one version of mfox to the next (a world generated from a seed stays the same
   after an update, §13.3). Nothing here may change the sequence: not the generator, not
   splitmix64 and its constants, not Lemire's method in mfox_random_int_between (nor when it draws
   again), not the 53 bits of mfox_random_float. lib/random.mfox is frozen too (how each function
   uses the draws). tests/t43_random prints the draws of a seed: it must never be regenerated
   for a change of sequence. A better generator would be a new function, never this one changed. */

static TLS uint64_t rng[4];
static TLS bool rng_ready;

/* splitmix64: spreads one 64-bit number over the state (as the authors of xoshiro advise). */
static uint64_t splitmix(uint64_t *x) {
    uint64_t z = (*x += 0x9e3779b97f4a7c15u);
    z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9u;
    z = (z ^ (z >> 27)) * 0x94d049bb133111ebu;
    return z ^ (z >> 31);
}

void mfox_random_seed(int64_t n) {
    uint64_t x = (uint64_t)n;
    for (int i = 0; i < 4; i++) rng[i] = splitmix(&x);
    rng_ready = true;
}

/* Started by the system at the first draw (getrandom), unless random.seed came first. */
static void rng_start(void) {
    if (getrandom(rng, sizeof rng, 0) != (ssize_t)sizeof rng || (rng[0] | rng[1] | rng[2] | rng[3]) == 0) {
        struct timespec ts;
        clock_gettime(CLOCK_REALTIME, &ts);
        mfox_random_seed((int64_t)((uint64_t)ts.tv_sec * 1000000007u ^ (uint64_t)ts.tv_nsec ^ ((uint64_t)getpid() << 32)));
    }
    rng_ready = true;
}

static uint64_t rotl(uint64_t x, int k) { return (x << k) | (x >> (64 - k)); }

static uint64_t rng_next(void) {
    if (!rng_ready) rng_start();
    uint64_t result = rotl(rng[1] * 5, 7) * 9;
    uint64_t t = rng[1] << 17;
    rng[2] ^= rng[0];
    rng[3] ^= rng[1];
    rng[1] ^= rng[2];
    rng[0] ^= rng[3];
    rng[2] ^= t;
    rng[3] = rotl(rng[3], 45);
    return result;
}

/* Without bias (Lemire's method): a number of the span, the multiplications whose low part falls
   in the first (2^64 mod span) values being drawn again. */
int64_t mfox_random_int_between(int64_t a, int64_t b) {
    uint64_t span = (uint64_t)b - (uint64_t)a + 1;
    if (span == 0) return (int64_t)rng_next();          /* the whole range of int */
    __uint128_t m = (__uint128_t)rng_next() * span;
    uint64_t low = (uint64_t)m;
    if (low < span) {
        uint64_t threshold = -span % span;
        while (low < threshold) {
            m = (__uint128_t)rng_next() * span;
            low = (uint64_t)m;
        }
    }
    return (int64_t)((uint64_t)a + (uint64_t)(m >> 64));
}

double mfox_random_float(void) { return (double)(rng_next() >> 11) * 0x1.0p-53; }

/* ---------- Threads and channels (§13.5) ----------
   A thread runs a function on a copy of what it captured; a channel carries copies of values from
   one thread to another (§13.5). The objects of mfox are counted without atomics: each thread has
   its own, never touched by another. A copy is built by the sending thread (count 1, no candidate),
   handed over whole, then belongs to the receiving thread alone: no object of a message stays in
   the candidate list of the sender (the copy functions never release what they build).

   One lock (sched) guards the channels, the threads and the count of waiting threads. A thread that
   must wait (receive, send, join) waits on a queue; when every thread alive waits that way, none
   can ever wake the others: a deadlock, which panics (§13.5). A thread blocked elsewhere (reading
   standard input, time.sleep) is not waiting in that sense. A queue that is woken removes its
   waiters from the count at once, so that a thread woken but not yet running is not counted. */

typedef struct {
    pthread_cond_t cv;
    int64_t n;              /* threads waiting on it */
    uint64_t gen;           /* bumped by each wake */
} WaitQueue;

static pthread_mutex_t sched = PTHREAD_MUTEX_INITIALIZER;
static int64_t threads_alive = 1;           /* the main thread included */
static int64_t threads_waiting;
static WaitQueue all_ended = {PTHREAD_COND_INITIALIZER, 0, 0};
static bool exit_wait_set;
/* Where the main thread waits: a deadlock is reported there, whichever thread finds it (the main
   thread lives until the end, so it is among the threads that wait), and the message does not
   depend on the order in which the threads came to wait. */
static Place main_wait;
static const char *main_wait_what = "";

static _Noreturn void deadlock(void) {
    started_at = (Place){NULL, 0, 0};
    char message[256];
    snprintf(message, sizeof message, "deadlock: every thread is waiting (on a channel, a thread or a Shared), so %s would wait forever",
             main_wait_what);
    mfox_panic(main_wait.file, main_wait.line, main_wait.column, message);
}

/* Waits on q (sched held) until it is woken; the caller tests its condition again. */
static void wait_on(WaitQueue *q, Place at, const char *what) {
    q->n++;
    threads_waiting++;
    if (!started_at.file) {
        main_wait = at;
        main_wait_what = what;
    }
    if (threads_waiting >= threads_alive) deadlock();
    uint64_t gen = q->gen;
    while (q->gen == gen) pthread_cond_wait(&q->cv, &sched);
}

static void wake(WaitQueue *q) {
    if (q->n == 0) return;
    threads_waiting -= q->n;
    q->n = 0;
    q->gen++;
    pthread_cond_broadcast(&q->cv);
}

static void queue_init(WaitQueue *q) {
    pthread_cond_init(&q->cv, NULL);
    q->n = 0;
    q->gen = 0;
}

/* ---------- Copies (§13.5): a memo of the objects already copied keeps the sharing and the cycles */

typedef struct {
    const void **from;
    void **to;
    int64_t len, cap;       /* cap: a power of 2 */
} CopyMemo;

void *mfox_copy_begin(void) {
    CopyMemo *m = calloc(1, sizeof *m);
    if (!m) out_of_memory();
    return m;
}

void mfox_copy_end(void *memo) {
    CopyMemo *m = memo;
    free(m->from);
    free(m->to);
    free(m);
}

static uint64_t memo_hash(const void *p) {
    uint64_t h = (uint64_t)(uintptr_t)p * 0x9E3779B97F4A7C15ull;
    return h ^ (h >> 29);
}

/* The copy already made of o (+1), or NULL. */
void *mfox_copy_seen(void *memo, const void *o) {
    CopyMemo *m = memo;
    if (m->cap == 0) return NULL;
    for (uint64_t i = memo_hash(o) & (uint64_t)(m->cap - 1);; i = (i + 1) & (uint64_t)(m->cap - 1)) {
        if (!m->from[i]) return NULL;
        if (m->from[i] == o) {
            mfox_retain(m->to[i]);
            return m->to[i];
        }
    }
}

static void memo_put(CopyMemo *m, const void *o, void *copy) {
    for (uint64_t i = memo_hash(o) & (uint64_t)(m->cap - 1);; i = (i + 1) & (uint64_t)(m->cap - 1)) {
        if (!m->from[i]) {
            m->from[i] = o;
            m->to[i] = copy;
            return;
        }
    }
}

void mfox_copy_note(void *memo, const void *o, void *copy) {
    CopyMemo *m = memo;
    if (2 * (m->len + 1) > m->cap) {
        CopyMemo bigger = {NULL, NULL, 0, m->cap ? 2 * m->cap : 64};
        bigger.from = calloc((size_t)bigger.cap, sizeof *bigger.from);
        bigger.to = calloc((size_t)bigger.cap, sizeof *bigger.to);
        if (!bigger.from || !bigger.to) out_of_memory();
        for (int64_t i = 0; i < m->cap; i++)
            if (m->from[i]) memo_put(&bigger, m->from[i], m->to[i]);
        free(m->from);
        free(m->to);
        m->from = bigger.from;
        m->to = bigger.to;
        m->cap = bigger.cap;
    }
    memo_put(m, o, copy);
    m->len++;
}

/* A str: immutable, so neither memo nor sharing to keep; a literal (immortal) is shared as it is. */
MfoxStr *mfox_str_copy(MfoxStr *s) {
    if (!s || s->header.counter < 0) return s;
    return str_from(s->bytes, s->len);
}

MfoxStrBuilder *mfox_builder_copy(MfoxStrBuilder *b, void *memo) {
    MfoxStrBuilder *c = mfox_copy_seen(memo, b);
    if (c) return c;
    c = mfox_alloc(sizeof(MfoxStrBuilder), &mfox_class_builder);
    mfox_copy_note(memo, b, c);
    if (b->len > 0) builder_append(c, b->bytes, b->len);
    return c;
}

/* Copies the cell at `from` into `to` (which holds the same bytes): generated for each type. */
typedef void (*CopyCell)(const void *from, void *to, void *memo);

MfoxArray *mfox_array_copy(MfoxArray *t, void *memo, CopyCell cell) {
    MfoxArray *c = mfox_copy_seen(memo, t);
    if (c) return c;
    c = array_like(t, t->len);
    mfox_copy_note(memo, t, c);
    if (t->len == 0) return c;
    memcpy(c->cells, t->cells, (size_t)(t->len * t->cell_size));
    c->len = t->len;
    if (cell)
        for (int64_t i = 0; i < t->len; i++) cell(t->cells + i * t->cell_size, c->cells + i * c->cell_size, memo);
    return c;
}

/* The keys of a dictionary that can be sent are base values or str (§13.5): the table is copied as
   it is (same order, same index), then each str key and each value. */
MfoxDict *mfox_dict_copy(MfoxDict *d, void *memo, CopyCell cell) {
    MfoxDict *c = mfox_copy_seen(memo, d);
    if (c) return c;
    c = mfox_alloc(sizeof(MfoxDict), &mfox_class_dict);
    int64_t counter = c->header.counter;
    *c = *d;
    c->header.counter = (counter & ~RC_ACYCLIC) | (d->header.counter & RC_ACYCLIC);
    c->probing = NULL; /* d may be copied by the __eq__ or the __hash__ of one of its keys */
    mfox_copy_note(memo, d, c);
    c->entries = malloc((size_t)(d->cap * d->entry_size));
    c->index = malloc((size_t)(2 * d->cap) * sizeof *c->index);
    if (!c->entries || !c->index) out_of_memory();
    memcpy(c->entries, d->entries, (size_t)(d->cap * d->entry_size));
    memcpy(c->index, d->index, (size_t)(2 * d->cap) * sizeof *c->index);
    for (int64_t i = 0; i < c->count; i++) {
        DictEntry *e = entry(c, i);
        if (!e->used) {
            if (counted_keys(c)) e->key = 0;
            continue;
        }
        if (c->key_kind == MFOX_KEY_STR) e->key = (int64_t)(intptr_t)mfox_str_copy((MfoxStr *)(intptr_t)e->key);
        if (cell) cell(entry_value(entry(d, i)), entry_value(e), memo);
    }
    return c;
}

/* t.copy() of a dictionary (§4.9): the table copied as it is, the keys shared (retained), each value
   copied by `cell` (NULL: its bytes are the copy). */
MfoxDict *mfox_dict_clone(MfoxDict *d, void *memo, CopyCell cell) {
    MfoxDict *c = mfox_copy_seen(memo, d);
    if (c) return c;
    c = mfox_alloc(sizeof(MfoxDict), &mfox_class_dict);
    int64_t counter = c->header.counter;
    *c = *d;
    c->header.counter = (counter & ~RC_ACYCLIC) | (d->header.counter & RC_ACYCLIC);
    c->probing = NULL; /* d may be copied by the __eq__ or the __hash__ of one of its keys */
    mfox_copy_note(memo, d, c);
    c->entries = malloc((size_t)(d->cap * d->entry_size));
    c->index = malloc((size_t)(2 * d->cap) * sizeof *c->index);
    if (!c->entries || !c->index) out_of_memory();
    memcpy(c->entries, d->entries, (size_t)(d->cap * d->entry_size));
    memcpy(c->index, d->index, (size_t)(2 * d->cap) * sizeof *c->index);
    for (int64_t i = 0; i < c->count; i++) {
        DictEntry *e = entry(c, i);
        if (!e->used) {
            if (counted_keys(c)) e->key = 0;
            continue;
        }
        if (counted_keys(c)) mfox_retain((void *)(intptr_t)e->key);
        if (cell) cell(entry_value(entry(d, i)), entry_value(e), memo);
    }
    return c;
}

/* An object of a class that implements Sendable: its copy function is the first entry of its
   itable for Sendable (the class of the object may be a subclass of the type known). */
typedef void *(*CopyObject)(void *object, void *memo);

void *mfox_copy_object(void *o, void *memo, const void *sendable) {
    if (!o) return NULL;
    void *const *it = mfox_find_itable(o, sendable);
    CopyObject copy;
    memcpy(&copy, &it[0], sizeof copy);    /* a function pointer kept in a table of void * */
    return copy(o, memo);
}

/* ---------- Channel[T] (§13.5) */

typedef void (*DropCell)(void *cell);

typedef struct {
    _Atomic int64_t refs;       /* the Channel objects that hold it, in all the threads */
    int64_t size;               /* of a value */
    int64_t capacity;           /* 0: each send waits until its value is received */
    int64_t room;               /* cells of the ring: the capacity, at least 1 */
    DropCell drop;              /* releases a value left in the channel */
    char *ring;
    int64_t head, count;
    uint64_t sent, taken;       /* values put and taken, since the start */
    bool closed;
    WaitQueue readers, writers;
    Place made;                 /* where it was created: the place of a receive through Iterator[T] (§9.8) */
} Channel;

void *mfox_channel_new(int64_t capacity, int64_t size, DropCell drop, const char *file, int64_t line, int64_t column) {
    if (capacity < 0) {
        char message[96];
        snprintf(message, sizeof message, "Channel(%lld): the capacity cannot be negative", (long long)capacity);
        mfox_panic(file, line, column, message);
    }
    Channel *c = calloc(1, sizeof *c);
    if (!c) out_of_memory();
    atomic_init(&c->refs, 1);
    c->size = size > 0 ? size : 1;
    c->capacity = capacity;
    c->room = capacity > 0 ? capacity : 1;
    if (c->room > INT64_MAX / 2 / c->size) out_of_memory();
    c->drop = drop;
    c->ring = calloc((size_t)c->room, (size_t)c->size);
    if (!c->ring) out_of_memory();
    queue_init(&c->readers);
    queue_init(&c->writers);
    c->made = (Place){file, line, column};
    return c;
}

/* One more Channel object for it (a copy sent to another thread). */
void mfox_channel_share(void *channel) {
    Channel *c = channel;
    atomic_fetch_add(&c->refs, 1);
}

/* A Channel object is freed: the last one releases the values left (in the thread that frees it). */
void mfox_channel_drop(void *channel) {
    Channel *c = channel;
    if (!c || atomic_fetch_sub(&c->refs, 1) != 1) return;
    if (c->drop)
        for (int64_t k = 0; k < c->count; k++) c->drop(c->ring + ((c->head + k) % c->room) * c->size);
    pthread_cond_destroy(&c->readers.cv);
    pthread_cond_destroy(&c->writers.cv);
    free(c->ring);
    free(c);
}

/* Puts the value at `cell` (a copy, owned) into the channel: waits while it is full, then, without
   capacity, until the value is received. Sending on a closed channel panics. */
void mfox_channel_send(void *channel, const void *cell, const char *file, int64_t line, int64_t column) {
    Channel *c = channel;
    Place at = {file, line, column};
    pthread_mutex_lock(&sched);
    while (!c->closed && c->count == c->room) wait_on(&c->writers, at, "this send");
    if (c->closed) {
        pthread_mutex_unlock(&sched);
        mfox_panic(file, line, column, "send on a closed channel");
    }
    memcpy(c->ring + ((c->head + c->count) % c->room) * c->size, cell, (size_t)c->size);
    c->count++;
    uint64_t mine = ++c->sent;
    wake(&c->readers);
    if (c->capacity == 0)
        while (c->taken < mine) wait_on(&c->writers, at, "this send (waiting for a receive)");
    pthread_mutex_unlock(&sched);
}

/* Takes the next value into `cell`: true; false (and the cell filled with zeros) once the channel is
   closed and empty. Waits while it is empty and open. */
bool mfox_channel_receive(void *channel, void *cell, const char *file, int64_t line, int64_t column) {
    Channel *c = channel;
    Place at = {file, line, column};
    pthread_mutex_lock(&sched);
    while (c->count == 0 && !c->closed) wait_on(&c->readers, at, "this receive");
    if (c->count == 0) {
        pthread_mutex_unlock(&sched);
        memset(cell, 0, (size_t)c->size);
        return false;
    }
    memcpy(cell, c->ring + c->head * c->size, (size_t)c->size);
    memset(c->ring + c->head * c->size, 0, (size_t)c->size);
    c->head = (c->head + 1) % c->room;
    c->count--;
    c->taken++;
    wake(&c->writers);
    pthread_mutex_unlock(&sched);
    return true;
}

/* ch.__next__(), called through Iterator[T] (§9.8): a receive whose place is where the channel was
   created, since a call through an itable does not know its caller's place. */
bool mfox_channel_receive_made(void *channel, void *cell) {
    Channel *c = channel;
    return mfox_channel_receive(channel, cell, c->made.file, c->made.line, c->made.column);
}

/* No more values: the receivers get those left, then null. Closing twice panics. */
void mfox_channel_close(void *channel, const char *file, int64_t line, int64_t column) {
    Channel *c = channel;
    pthread_mutex_lock(&sched);
    if (c->closed) {
        pthread_mutex_unlock(&sched);
        mfox_panic(file, line, column, "the channel is already closed");
    }
    c->closed = true;
    wake(&c->readers);
    wake(&c->writers);
    pthread_mutex_unlock(&sched);
}

/* ---------- Thread[T] (§13.5) */

typedef void (*ThreadEntry)(void *fn, void *env, void *out);

typedef struct {
    pthread_t id;
    Place start;
    ThreadEntry entry;          /* calls fn(env), stores its result into out */
    void *fn, *env;
    int64_t size;               /* of the result */
    DropCell drop;              /* releases a result never read */
    bool is_result;             /* T!: the result starts with its error */
    bool done, joined;
    WaitQueue end;
    uint64_t seed;              /* of its random generator, drawn from that of its parent */
    bool seeded;
    size_t stack_size;
    char *result;
} ThreadCore;

static void wait_for_all(void) {
    pthread_mutex_lock(&sched);
    while (threads_alive > 1) wait_on(&all_ended, (Place){NULL, 0, 0}, "the end of the program (waiting for the threads)");
    pthread_mutex_unlock(&sched);
}

static void *thread_main(void *arg) {
    ThreadCore *t = arg;
    started_at = t->start;
    snprintf(overflow_message, sizeof overflow_message, "panic: stack overflow (in the thread started at %s:%lld:%lld)\n",
             t->start.file, (long long)t->start.line, (long long)t->start.column);
    char *alternate = malloc(1 << 16);
    if (!alternate) out_of_memory();
    stack_t ss = {.ss_sp = alternate, .ss_size = 1 << 16, .ss_flags = 0};
    stack_top = __builtin_frame_address(0);
    stack_limit = t->stack_size;
    sigaltstack(&ss, NULL);
    if (t->seeded) mfox_random_seed((int64_t)t->seed);

    t->entry(t->fn, t->env, t->result);
    mfox_release(t->env);
    t->env = NULL;
    /* Nothing of this thread may stay in its candidate list: the result goes to another thread. */
    while (roots.len > 0) collect();
    free(roots.v);
    free(marking.v);
    free(blacken.v);
    free(garbage.v);
    roots = marking = blacken = garbage = (Stack){NULL, 0, 0};
    free(read_buffer);
    free(read_parts);
    for (int64_t i = 0; i < dir_name_count; i++) free(dir_names[i]);
    free(dir_names);
    free(io_message);
    free(net_text);
    free(net_bytes);
    free(temp_path);
    atomic_fetch_add(&exited_live, live_objects);

    pthread_mutex_lock(&sched);
    t->done = true;
    wake(&t->end);
    threads_alive--;
    wake(&all_ended);
    if (threads_alive > 0 && threads_waiting >= threads_alive) deadlock();
    pthread_mutex_unlock(&sched);
    ss.ss_flags = SS_DISABLE;
    sigaltstack(&ss, NULL);
    free(alternate);
    return NULL;
}

static ThreadCore *thread_begin(void *fn, void *env, ThreadEntry entry, int64_t size, DropCell drop, int32_t is_result, const char *file,
                                int64_t line, int64_t column, const void *arg);

/* Starts fn(env) in a new thread; env, a copy, belongs to it. */
void *mfox_thread_start(void *fn, void *env, ThreadEntry entry, int64_t size, DropCell drop, int32_t is_result, const char *file,
                        int64_t line, int64_t column) {
    return thread_begin(fn, env, entry, size, drop, is_result, file, line, column, NULL);
}

/* The same; arg (when not NULL) is put into the result cell first, where entry finds it (a size of
   at least a pointer): what net.Listener.serve gives to each connection thread. */
static ThreadCore *thread_begin(void *fn, void *env, ThreadEntry entry, int64_t size, DropCell drop, int32_t is_result, const char *file,
                                int64_t line, int64_t column, const void *arg) {
    ThreadCore *t = calloc(1, sizeof *t);
    if (!t) out_of_memory();
    t->start = (Place){file, line, column};
    t->entry = entry;
    t->fn = fn;
    t->env = env;
    t->size = size;
    t->drop = drop;
    t->is_result = is_result != 0;
    t->result = calloc(1, (size_t)(size > 0 ? size : 1));
    if (!t->result) out_of_memory();
    if (arg) memcpy(t->result, &arg, sizeof arg);
    queue_init(&t->end);
    if (rng_ready) {
        t->seed = rng_next();
        t->seeded = true;
    }
    struct rlimit r;
    size_t stack = (size_t)8 << 20;
    if (getrlimit(RLIMIT_STACK, &r) == 0 && r.rlim_cur != RLIM_INFINITY && r.rlim_cur > (rlim_t)(1 << 20)) stack = (size_t)r.rlim_cur;
    if (stack > (size_t)1 << 30) stack = (size_t)1 << 30;
    t->stack_size = stack;
    pthread_attr_t attr;
    pthread_attr_init(&attr);
    pthread_attr_setstacksize(&attr, stack);
    pthread_mutex_lock(&sched);
    if (!exit_wait_set) {
        exit_wait_set = true;
        atexit(wait_for_all);           /* registered last: runs before the other handlers */
    }
    threads_alive++;
    pthread_mutex_unlock(&sched);
    if (pthread_create(&t->id, &attr, thread_main, t) != 0) {
        pthread_mutex_lock(&sched);
        threads_alive--;
        pthread_mutex_unlock(&sched);
        mfox_panic(file, line, column, "cannot start a thread (too many threads?)");
    }
    pthread_attr_destroy(&attr);
    return t;
}

/* t.join(): waits for the end of the thread, then moves its result into out. */
void mfox_thread_join(void *thread, void *out, const char *file, int64_t line, int64_t column) {
    ThreadCore *t = thread;
    pthread_mutex_lock(&sched);
    if (t->joined) {
        pthread_mutex_unlock(&sched);
        mfox_panic(file, line, column, "join: the result of this thread was already taken");
    }
    while (!t->done) wait_on(&t->end, (Place){file, line, column}, "this join");
    t->joined = true;
    pthread_mutex_unlock(&sched);
    if (t->size > 0) {              /* a thread that returns nothing: no result */
        memcpy(out, t->result, (size_t)t->size);
        memset(t->result, 0, (size_t)t->size);
    }
}

/* The Thread object is freed (at the latest at the end of the block that holds it, §13.5): the
   thread is waited for; a result never read is released, an error never read panics. */
void mfox_thread_drop(void *thread) {
    ThreadCore *t = thread;
    if (!t) return;
    pthread_mutex_lock(&sched);
    while (!t->done) wait_on(&t->end, t->start, "the end of the block that holds this thread (it waits for its end)");
    pthread_mutex_unlock(&sched);
    pthread_join(t->id, NULL);
    if (!t->joined) {
        void *error = t->is_result ? *(void **)t->result : NULL;
        if (error && returning.error) {
            /* freed while a try returns another error: both are said, the one returned is not lost */
            const MfoxStr *mine = error_message(error);
            const MfoxStr *m = error_message(returning.error);
            const char *mine_cls = ((const MfoxHeader *)error)->cls->name;
            const char *cls = ((const MfoxHeader *)returning.error)->cls->name;
            const char *file = returning.file ? returning.file : "?";
            size_t n = strlen(file) + strlen(cls) + strlen(mine_cls) + (size_t)m->len + (size_t)mine->len + 160;
            char *message = malloc(n);
            if (!message) out_of_memory();
            int k = snprintf(message, n, "this thread returned an error that was never read (%s): %.*s; it was freed while the "
                             "try of %s:%lld returned another error (%s): %.*s", mine_cls, (int)mine->len, mine->bytes,
                             file, (long long)returning.line, cls, (int)m->len, m->bytes);
            (void)k;
            mfox_panic(t->start.file, t->start.line, t->start.column, message);
        }
        if (error) panic_error(t->start.file, t->start.line, t->start.column, error, "this thread returned an error that was never read (read it with join)");
        if (t->drop) t->drop(t->result);
    }
    pthread_cond_destroy(&t->end.cv);
    free(t->result);
    free(t);
}

/* The bodies of lib/thread.mfox are never run (the compiler compiles each use): what they name. */
void *mfox_thread_compiled(void) { return NULL; }

/* ---------- Shared[T] (§13.5): a value shared between threads, under a lock ----------
   The value lives in a world of its own: its objects are only touched by the thread that holds
   the lock, inside s.with(f). Nothing of a thread enters it and nothing leaves it without a copy:
   the captures of f are copied in when it starts, its result copied out when it ends. Each Shared
   has its own candidate list and detector state (GcState); the thread that holds it swaps them with
   its own for the time of f, so that what f releases goes to the list of the Shared. A thread that
   waits for the lock waits on a queue, counted by the detection of deadlocks. Taking a Shared while
   holding another records the order (an edge of a graph, like the lockdep of Linux): taking two
   Shareds in both orders panics at once, even if the deadlock has not happened. */

typedef struct {
    Stack roots, marking, blacken, garbage;
    int64_t roots_len, threshold, since_pass, freeing;
    bool pending, collecting;
    MfoxHeader *dying;
} GcState;

/* Exchanges the state of the cycle detector of this thread with *g. */
static void gc_swap(GcState *g) {
    GcState mine = {roots, marking, blacken, garbage, roots_len, threshold, since_pass, freeing, collect_pending, collecting, dying};
    roots = g->roots;
    marking = g->marking;
    blacken = g->blacken;
    garbage = g->garbage;
    roots_len = g->roots_len;
    threshold = g->threshold;
    since_pass = g->since_pass;
    freeing = g->freeing;
    collect_pending = g->pending;
    collecting = g->collecting;
    dying = g->dying;
    *g = mine;
}

typedef struct {
    _Atomic int64_t refs;       /* the Shared objects that hold it, in all the threads */
    void *value;                /* an object, an array or a dictionary (§13.5) */
    int64_t id;                 /* never reused: the graph of the orders names it */
    Place made;
    const void *holder;         /* the thread that holds it (the address of its held_count), or NULL */
    WaitQueue waiters;
    GcState gc;                 /* while held: the state of the holder; otherwise its own */
} SharedCore;

/* The order in which two Shareds were taken (from held, then to), and where (sched held). */
typedef struct {
    int64_t from, to;
    Place at;
    Place from_made, to_made;
} SharedEdge;

static SharedEdge *shared_edges;
static int64_t shared_edge_count, shared_edge_cap;
static int64_t shared_ids;

static TLS SharedCore **held;               /* the Shareds this thread holds, innermost last */
static TLS int64_t held_count, held_cap;

void *mfox_shared_new(void *value, const char *file, int64_t line, int64_t column) {
    SharedCore *s = calloc(1, sizeof *s);
    if (!s) out_of_memory();
    atomic_init(&s->refs, 1);
    s->value = value;
    s->made = (Place){file, line, column};
    s->gc.threshold = START_THRESHOLD;
    queue_init(&s->waiters);
    pthread_mutex_lock(&sched);
    s->id = ++shared_ids;
    pthread_mutex_unlock(&sched);
    return s;
}

void mfox_shared_share(void *shared) {
    SharedCore *s = shared;
    atomic_fetch_add(&s->refs, 1);
}

/* The last Shared object is freed: the value is released in the world of the Shared, with a
   detector state of its own (this may run inside free_contents, or a pass, of this thread). */
void mfox_shared_drop(void *shared) {
    SharedCore *s = shared;
    if (!s || atomic_fetch_sub(&s->refs, 1) != 1) return;
    gc_swap(&s->gc);
    mfox_release(s->value);
    while (roots.len > 0) collect();
    free(roots.v);
    free(marking.v);
    free(blacken.v);
    free(garbage.v);
    roots = marking = blacken = garbage = (Stack){NULL, 0, 0};
    gc_swap(&s->gc);
    pthread_mutex_lock(&sched);
    int64_t n = 0;
    for (int64_t i = 0; i < shared_edge_count; i++)
        if (shared_edges[i].from != s->id && shared_edges[i].to != s->id) shared_edges[n++] = shared_edges[i];
    shared_edge_count = n;
    pthread_mutex_unlock(&sched);
    pthread_cond_destroy(&s->waiters.cv);
    free(s);
}

/* An edge of the graph from `from` to `to`, or NULL (sched held). */
static SharedEdge *shared_edge(int64_t from, int64_t to) {
    for (int64_t i = 0; i < shared_edge_count; i++)
        if (shared_edges[i].from == from && shared_edges[i].to == to) return &shared_edges[i];
    return NULL;
}

/* The first edge of a path from `from` to `to` in the graph, or NULL (sched held). Depth first,
   each node once. */
static SharedEdge *shared_path(int64_t from, int64_t to, int64_t *seen, int64_t *n_seen) {
    for (int64_t i = 0; i < *n_seen; i++)
        if (seen[i] == from) return NULL;
    seen[(*n_seen)++] = from;
    for (int64_t i = 0; i < shared_edge_count; i++) {
        SharedEdge *e = &shared_edges[i];
        if (e->from != from) continue;
        if (e->to == to || shared_path(e->to, to, seen, n_seen)) return e;
    }
    return NULL;
}

static bool same_place(Place a, Place b) {
    return a.line == b.line && a.column == b.column && a.file && b.file && strcmp(a.file, b.file) == 0;
}

/* Taking s while holding h, when the graph already leads from s to h: both orders (sched held). */
static _Noreturn void shared_order_panic(SharedCore *s, SharedEdge *e, Place at) {
    pthread_mutex_unlock(&sched);
    char first[200], second[200], message[700];
    snprintf(first, sizeof first, "the Shared made at %s:%lld", e->from_made.file, (long long)e->from_made.line);
    if (same_place(e->from_made, e->to_made)) snprintf(second, sizeof second, "another one made there");
    else snprintf(second, sizeof second, "the one made at %s:%lld", e->to_made.file, (long long)e->to_made.line);
    (void)s;
    snprintf(message, sizeof message,
             "these Shareds are taken in both orders (%s then %s, taken at %s:%lld; the other order here): this can deadlock; "
             "share both values in one Shared (for example a Bank that holds the accounts)",
             first, second, e->at.file, (long long)e->at.line);
    mfox_panic(at.file, at.line, at.column, message);
}

/* s.with(f) begins: waits for the lock, then gives the value. A with inside a with on the same
   Shared panics; so does an order of two Shareds that is the reverse of one already seen. */
void *mfox_shared_enter(void *shared, const char *file, int64_t line, int64_t column) {
    SharedCore *s = shared;
    Place at = {file, line, column};
    const void *me = &held_count;
    pthread_mutex_lock(&sched);
    if (s->holder == me) {
        pthread_mutex_unlock(&sched);
        mfox_panic(file, line, column, "this Shared is already held by this thread: a with inside its own with would wait forever");
    }
    for (int64_t i = 0; i < held_count; i++) {
        SharedCore *h = held[i];
        if (shared_edge(h->id, s->id)) continue;
        int64_t n_seen = 0;
        int64_t *seen = malloc((size_t)(shared_ids + 1) * sizeof *seen);
        if (!seen) out_of_memory();
        SharedEdge *back = shared_path(s->id, h->id, seen, &n_seen);
        free(seen);
        if (back) shared_order_panic(s, back, at);
        if (shared_edge_count == shared_edge_cap) {
            shared_edge_cap = shared_edge_cap ? 2 * shared_edge_cap : 16;
            shared_edges = realloc(shared_edges, (size_t)shared_edge_cap * sizeof *shared_edges);
            if (!shared_edges) out_of_memory();
        }
        shared_edges[shared_edge_count++] = (SharedEdge){h->id, s->id, at, h->made, s->made};
    }
    while (s->holder) wait_on(&s->waiters, at, "this with");
    s->holder = me;
    pthread_mutex_unlock(&sched);
    if (held_count == held_cap) {
        held_cap = held_cap ? 2 * held_cap : 4;
        held = realloc(held, (size_t)held_cap * sizeof *held);
        if (!held) out_of_memory();
    }
    held[held_count++] = s;
    gc_swap(&s->gc);
    return s->value;
}

/* s.with(f) ends: this thread gets its own detector state back, then the lock is released. */
void mfox_shared_leave(void *shared) {
    SharedCore *s = shared;
    gc_swap(&s->gc);
    held_count--;
    if (held_count == 0) {
        free(held);
        held = NULL;
        held_cap = 0;
    }
    pthread_mutex_lock(&sched);
    s->holder = NULL;
    wake(&s->waiters);
    pthread_mutex_unlock(&sched);
}

/* ---------- net (§13.6): TCP, blocking, one thread per connection ----------
   A Conn holds a socket, its read buffer and its write buffer (written at a flush, before each
   read, when it grows past 64 KiB, and at the close). The first error (read, write, timeout) is
   kept: the reads that follow give it again, the writes are dropped, and close returns it if it
   was never returned. A connection of net.connect belongs to the program: an error never
   returned panics when it is freed (like an io.Writer). A connection made by serve belongs to it:
   serve closes it when the function has finished, and writes an error never returned on stderr. */

typedef struct {
    int fd;
    char *remote;               /* "1.2.3.4:5678", "[::1]:5678": the start of its messages */
    Place at;                   /* where net.connect was called: the place of a panic when it is freed */
    _Atomic double timeout;            /* seconds for each read and each write; 0: none */
    int error;                  /* the first error (an errno; ETIMEDOUT for a timeout), 0: none */
    bool reported;              /* that error was returned to the program */
    bool closed, served, eof;
    char *in;                   /* bytes received, not read yet: in[in_start, in_len) */
    size_t in_start, in_len, in_cap;
    char *out;                  /* bytes written, not sent yet */
    size_t out_len, out_cap;
    int64_t lines;              /* lines read so far: the line of an invalid UTF-8 byte */
    /* c.split() (§13.6): the writer is shared with other threads. The socket then stays open until
       the Conn and the writer are both freed (refs); closing the Conn only shuts it down (gone),
       so that the writer never writes to a number that another file has taken. */
    atomic_int refs;
    bool split;
    atomic_bool gone;
} NetConn;


static const char *net_reason(int e) {
    switch (e) {
    case ETIMEDOUT: return "timed out";
    case ECONNREFUSED: return "connection refused";
    case ECONNRESET: return "connection reset by the peer";
    case EPIPE: return "the peer closed the connection";
    case ENOTCONN: return "the connection is closed";
    case EADDRINUSE: return "address already in use";
    case EADDRNOTAVAIL: return "address not available on this machine";
    case EACCES: return "permission denied (a port below 1024 needs special rights)";
    case EHOSTUNREACH: return "host unreachable";
    case ENETUNREACH: return "network unreachable";
    case EMFILE: return "too many open files";
    case ENFILE: return "too many open files in the system";
    case ENOBUFS: case ENOMEM: return "out of memory";
    case LINE_TOO_LONG: return line_too_long;
    default: return strerror(e);
    }
}

/* The reason of a failed getaddrinfo. Without a free descriptor, it cannot read /etc/hosts and says
   "Name or service not known" (or leaves another errno): the descriptors are looked at first. */
static const char *net_lookup_reason(int g) {
    int probe = open("/dev/null", O_RDONLY | O_CLOEXEC);
    if (probe < 0 && (errno == EMFILE || errno == ENFILE)) return errno == EMFILE ? "too many open files" : "too many open files in the system";
    if (probe >= 0) close(probe);
    return g == EAI_SYSTEM ? strerror(errno) : gai_strerror(g);
}

static const char *net_keep_text(const char *a, const char *b) {
    size_t size = strlen(a) + strlen(b) + 3;
    char *t = malloc(size);
    if (!t) out_of_memory();
    snprintf(t, size, "%s: %s", a, b);
    free(net_text);
    net_text = t;
    return t;
}

/* "host:port", "[::1]:port" */
static char *net_address(const char *host, int64_t port) {
    size_t size = strlen(host) + 32;
    char *t = malloc(size);
    if (!t) out_of_memory();
    if (strchr(host, ':')) snprintf(t, size, "[%s]:%lld", host, (long long)port);
    else snprintf(t, size, "%s:%lld", host, (long long)port);
    return t;
}

static char *net_peer(const struct sockaddr *a, socklen_t n) {
    char host[256], port[32];
    if (getnameinfo(a, n, host, sizeof host, port, sizeof port, NI_NUMERICHOST | NI_NUMERICSERV) != 0) {
        char *t = strdup("?");
        if (!t) out_of_memory();
        return t;
    }
    return net_address(host, strtoll(port, NULL, 10));
}

static void net_blocking(int fd, bool blocking) {
    int flags = fcntl(fd, F_GETFL);
    if (flags < 0) return;
    fcntl(fd, F_SETFL, blocking ? flags & ~O_NONBLOCK : flags | O_NONBLOCK);
}

static NetConn *net_conn_new(int fd, char *remote, Place at, bool served) {
    NetConn *c = calloc(1, sizeof *c);
    if (!c) out_of_memory();
    c->fd = fd;
    c->remote = remote;
    c->at = at;
    c->served = served;
    atomic_init(&c->refs, 1);
    atomic_init(&c->gone, false);
    int one = 1;
    setsockopt(fd, IPPROTO_TCP, TCP_NODELAY, &one, sizeof one);       /* the buffer is ours */
    return c;
}

/* Waits until fd is ready (POLLIN or POLLOUT), at most `timeout` seconds (0: no limit): 0, or an errno. */
static int net_wait(int fd, short events, double timeout) {
    if (timeout <= 0) return 0;
    struct pollfd p = {.fd = fd, .events = events};
    int ms = timeout * 1000 > INT_MAX ? INT_MAX : (int)(timeout * 1000);
    if (ms < 1) ms = 1;
    for (;;) {
        int r = poll(&p, 1, ms);
        if (r > 0) return 0;
        if (r == 0) return ETIMEDOUT;
        if (errno != EINTR) return errno;
    }
}

static void net_fail(NetConn *c, int e) {
    if (!c->error) c->error = e;
}

/* Sends the write buffer: false on an error (kept). */
static bool net_send_out(NetConn *c) {
    size_t done = 0;
    while (done < c->out_len && !c->error) {
        int e = net_wait(c->fd, POLLOUT, c->timeout);
        if (e) {
            net_fail(c, e);
            break;
        }
        ssize_t n = send(c->fd, c->out + done, c->out_len - done, MSG_NOSIGNAL);
        if (n < 0) {
            if (errno == EINTR) continue;
            net_fail(c, errno);
            break;
        }
        done += (size_t)n;
    }
    c->out_len = 0;
    return !c->error;
}

/* Receives more bytes (after sending what was written): > 0, 0 at the end, -1 on an error (kept). */
static ssize_t net_fill(NetConn *c) {
    if (c->error) return -1;
    if (c->eof) return 0;
    if (c->out_len > 0 && !net_send_out(c)) return -1;
    if (c->in_start > 0) {
        memmove(c->in, c->in + c->in_start, c->in_len - c->in_start);
        c->in_len -= c->in_start;
        c->in_start = 0;
    }
    if (c->in_cap - c->in_len < 4096) {
        c->in_cap = c->in_cap ? c->in_cap * 2 : 8192;
        char *t = realloc(c->in, c->in_cap);
        if (!t) out_of_memory();
        c->in = t;
    }
    for (;;) {
        int e = net_wait(c->fd, POLLIN, c->timeout);
        if (e) {
            net_fail(c, e);
            return -1;
        }
        ssize_t n = recv(c->fd, c->in + c->in_len, c->in_cap - c->in_len, 0);
        if (n < 0 && errno == EINTR) continue;
        if (n < 0) {
            net_fail(c, errno);
            return -1;
        }
        if (n == 0) c->eof = true;
        c->in_len += (size_t)n;
        return n;
    }
}

/* Keeps n bytes taken from the read buffer as the text read (§13.3): its number of parts. */
static int64_t net_take_text(NetConn *c, size_t n, size_t skip) {
    char *t = malloc(n + 1);
    if (!t) out_of_memory();
    memcpy(t, c->in + c->in_start, n);
    t[n] = 0;
    c->in_start += n + skip;
    return keep_read(t, n);
}

static int64_t net_error_result(NetConn *c, int32_t report) {
    if (report) c->reported = true;
    return -2;
}

/* A line longer than LINE_LIMIT: the error of the connection, kept like a timeout (§13.6): the
   connection is not read any further, the reads and writes that follow return it, and close (or
   serve) closes it. What was received is dropped: the memory it takes is freed. */
static int64_t net_too_long(NetConn *c, int32_t report) {
    net_fail(c, LINE_TOO_LONG);
    free(c->in);
    c->in = NULL;
    c->in_start = c->in_len = c->in_cap = 0;
    return net_error_result(c, report);
}

/* A line, without '\n' or "\r\n": its number of parts; -1 at the end, -2 on an error (kept, and
   counted as returned when `report`). The last line may lack its '\n'; a line is at most
   LINE_LIMIT bytes. */
int64_t mfox_net_read_line(void *conn, int32_t report) {
    NetConn *c = conn;
    size_t scanned = 0;
    for (;;) {
        size_t avail = c->in_len - c->in_start;
        char *start = avail > 0 ? c->in + c->in_start : NULL;
        char *nl = avail > scanned ? memchr(start + scanned, '\n', avail - scanned) : NULL;
        if (nl) {
            size_t n = (size_t)(nl - start);
            size_t cut = n > 0 && start[n - 1] == '\r' ? n - 1 : n;
            if (cut > LINE_LIMIT) return net_too_long(c, report);
            c->lines++;
            return net_take_text(c, cut, n - cut + 1);
        }
        if (avail > LINE_LIMIT + 1) return net_too_long(c, report);    /* the last byte may be the '\r' of "\r\n" */
        scanned = avail;
        ssize_t got = net_fill(c);
        if (got < 0) return net_error_result(c, report);
        if (got == 0) {
            avail = c->in_len - c->in_start;
            if (avail == 0) return -1;
            if (avail > LINE_LIMIT) return net_too_long(c, report);
            c->lines++;
            return net_take_text(c, avail, 0);
        }
    }
}

/* All the rest, until the peer closes: its number of parts; -2 on an error. */
int64_t mfox_net_read_all(void *conn) {
    NetConn *c = conn;
    for (;;) {
        ssize_t got = net_fill(c);
        if (got < 0) return net_error_result(c, 1);
        if (got == 0) {
            size_t n = c->in_len - c->in_start;
            bool partial = n > 0 && c->in[c->in_len - 1] != '\n';
            int64_t parts = net_take_text(c, n, 0);
            c->lines += count_newlines(read_buffer, (int64_t)n) + partial;
            return parts;
        }
    }
}

/* The lines read so far from conn. */
int64_t mfox_net_lines(void *conn) { return ((NetConn *)conn)->lines; }

/* At most max bytes (max >= 1), kept for mfox_net_byte: their number; -1 at the end, -2 on an error. */
int64_t mfox_net_read(void *conn, int64_t max) {
    NetConn *c = conn;
    if (c->in_len == c->in_start) {
        ssize_t got = net_fill(c);
        if (got < 0) return net_error_result(c, 1);
        if (got == 0) return -1;
    }
    size_t n = c->in_len - c->in_start;
    if ((int64_t)n > max) n = (size_t)max;
    free(net_bytes);
    net_bytes = malloc(n);
    if (!net_bytes) out_of_memory();
    memcpy(net_bytes, c->in + c->in_start, n);
    net_bytes_len = (int64_t)n;
    c->in_start += n;
    return (int64_t)n;
}

uint8_t mfox_net_byte(int64_t i) { return i >= 0 && i < net_bytes_len ? net_bytes[i] : 0; }

/* Adds n bytes to the write buffer; after an error, nothing more. */
void mfox_net_put(void *conn, const char *bytes, int64_t n) {
    NetConn *c = conn;
    if (c->error || n <= 0) return;
    if (c->out_len + (size_t)n > c->out_cap) {
        while (c->out_len + (size_t)n > c->out_cap) c->out_cap = c->out_cap ? c->out_cap * 2 : 8192;
        char *t = realloc(c->out, c->out_cap);
        if (!t) out_of_memory();
        c->out = t;
    }
    memcpy(c->out + c->out_len, bytes, (size_t)n);
    c->out_len += (size_t)n;
    if (c->out_len >= 65536) net_send_out(c);
}

void mfox_net_put_byte(void *conn, uint8_t b) {
    char x = (char)b;
    mfox_net_put(conn, &x, 1);
}

/* Sends the write buffer: 0, or -1 (the error kept, now returned). */
int32_t mfox_net_flush(void *conn) {
    NetConn *c = conn;
    if (c->out_len > 0) net_send_out(c);
    if (!c->error) return 0;
    c->reported = true;
    return -1;
}

static void net_shut(NetConn *c) {
    if (c->closed) return;
    if (c->out_len > 0) net_send_out(c);
    if (c->split) {             /* the writer may still use the socket: shut down, closed with the last of them */
        atomic_store(&c->gone, true);
        shutdown(c->fd, SHUT_RDWR);
    } else {
        close(c->fd);
        c->fd = -1;
    }
    c->closed = true;
}

/* The Conn or its writer is freed: the last one closes the socket and frees the connection. */
static void net_release(NetConn *c) {
    if (atomic_fetch_sub(&c->refs, 1) != 1) return;
    if (c->fd >= 0) close(c->fd);
    free(c->remote);
    free(c->in);
    free(c->out);
    free(c);
}

/* Closes: 0, or -1 for an error never returned (now returned). A second close does nothing. */
int32_t mfox_net_close(void *conn) {
    NetConn *c = conn;
    if (c->closed) return 0;
    net_shut(c);
    if (!c->error || c->reported) return 0;
    c->reported = true;
    return -1;
}

int32_t mfox_net_closed(void *conn) { return ((NetConn *)conn)->closed; }
const char *mfox_net_remote(void *conn) { return ((NetConn *)conn)->remote; }
void mfox_net_set_timeout(void *conn, double seconds) { ((NetConn *)conn)->timeout = seconds; }

/* The message of the error kept: "1.2.3.4:5678: timed out". */
const char *mfox_net_message(void *conn) {
    NetConn *c = conn;
    return net_keep_text(c->remote, net_reason(c->error ? c->error : EIO));
}

/* The Conn object is freed: closed first; an error never returned panics, at the place of the
   connect (a connection of serve: serve has reported it already). */
void mfox_net_conn_drop(void *conn) {
    NetConn *c = conn;
    if (!c) return;
    net_shut(c);
    if (c->error && !c->reported && !c->served) {
        const char *m = mfox_net_message(c);
        size_t size = strlen(m) + 96;
        char *message = malloc(size);
        if (!message) out_of_memory();
        snprintf(message, size, "this connection had an error that was never read (read it with close): %s", m);
        mfox_panic(c->at.file, c->at.line, c->at.column, message);
    }
    net_release(c);
}

/* ---------- c.split() (§13.6): a reader, which stays in the thread of the Conn (the ConnReader
   reads through the Conn itself), and a writer, Sendable: its copies are the same writer, used
   from any thread, one write at a time. The writer keeps its own buffer and its own first error;
   once the Conn is closed (by serve, by close, or freed), its writes fail: "the connection is
   closed". Its close sends the buffer and shuts the writing side down: the peer reads the end. */

typedef struct {
    NetConn *c;
    atomic_int refs;            /* the copies of the ConnWriter */
    pthread_mutex_t lock;       /* one thread at a time: a message is not cut by another one */
    char *out;
    size_t out_len, out_cap;
    int error;                  /* the first error, 0: none */
    bool reported, closed;      /* closed: by w.close() */
} NetWriter;

/* What was written to c is sent first. */
void *mfox_net_split(void *conn) {
    NetConn *c = conn;
    if (c->out_len > 0) net_send_out(c);
    c->split = true;
    atomic_fetch_add(&c->refs, 1);
    NetWriter *w = calloc(1, sizeof *w);
    if (!w) out_of_memory();
    w->c = c;
    atomic_init(&w->refs, 1);
    pthread_mutex_init(&w->lock, NULL);
    return w;
}

/* Sends the buffer (the lock held): false on an error (kept). */
static bool net_writer_send(NetWriter *w) {
    NetConn *c = w->c;
    size_t done = 0;
    while (done < w->out_len && !w->error) {
        if (atomic_load(&c->gone)) {
            w->error = ENOTCONN;
            break;
        }
        int e = net_wait(c->fd, POLLOUT, c->timeout);
        if (e) {
            w->error = e;
            break;
        }
        ssize_t n = send(c->fd, w->out + done, w->out_len - done, MSG_NOSIGNAL);
        if (n < 0) {
            if (errno == EINTR) continue;
            w->error = atomic_load(&c->gone) ? ENOTCONN : errno;
            break;
        }
        done += (size_t)n;
    }
    w->out_len = 0;
    return !w->error;
}

void mfox_net_writer_put(void *writer, const char *bytes, int64_t n) {
    NetWriter *w = writer;
    pthread_mutex_lock(&w->lock);
    if (!w->error && n > 0) {
        if (w->out_len + (size_t)n > w->out_cap) {
            while (w->out_len + (size_t)n > w->out_cap) w->out_cap = w->out_cap ? w->out_cap * 2 : 8192;
            char *t = realloc(w->out, w->out_cap);
            if (!t) out_of_memory();
            w->out = t;
        }
        memcpy(w->out + w->out_len, bytes, (size_t)n);
        w->out_len += (size_t)n;
        if (w->out_len >= 65536) net_writer_send(w);
    }
    pthread_mutex_unlock(&w->lock);
}

void mfox_net_writer_put_byte(void *writer, uint8_t b) {
    char x = (char)b;
    mfox_net_writer_put(writer, &x, 1);
}

/* Sends the buffer: 0, or -1 (the error kept, now returned). */
int32_t mfox_net_writer_flush(void *writer) {
    NetWriter *w = writer;
    pthread_mutex_lock(&w->lock);
    if (w->out_len > 0) net_writer_send(w);
    int32_t r = 0;
    if (w->error) {
        w->reported = true;
        r = -1;
    }
    pthread_mutex_unlock(&w->lock);
    return r;
}

/* Sends the buffer, then shuts the writing side down: 0, or -1 for an error never returned. A
   second close does nothing. */
int32_t mfox_net_writer_close(void *writer) {
    NetWriter *w = writer;
    pthread_mutex_lock(&w->lock);
    int32_t r = 0;
    if (!w->closed) {
        if (w->out_len > 0) net_writer_send(w);
        if (!atomic_load(&w->c->gone)) shutdown(w->c->fd, SHUT_WR);
        w->closed = true;
        if (w->error && !w->reported) {
            w->reported = true;
            r = -1;
        }
    }
    pthread_mutex_unlock(&w->lock);
    return r;
}

int32_t mfox_net_writer_closed(void *writer) {
    NetWriter *w = writer;
    pthread_mutex_lock(&w->lock);
    int32_t r = w->closed;
    pthread_mutex_unlock(&w->lock);
    return r;
}

const char *mfox_net_writer_remote(void *writer) { return ((NetWriter *)writer)->c->remote; }

/* The message of the error kept: "1.2.3.4:5678: the connection is closed". */
const char *mfox_net_writer_message(void *writer) {
    NetWriter *w = writer;
    pthread_mutex_lock(&w->lock);
    int e = w->error ? w->error : EIO;
    pthread_mutex_unlock(&w->lock);
    return net_keep_text(w->c->remote, net_reason(e));
}

void mfox_net_writer_share(void *writer) { atomic_fetch_add(&((NetWriter *)writer)->refs, 1); }

/* The last copy of the writer is freed: its buffer is sent; an error never returned is written
   on stderr for a connection of serve (the server goes on), and panics for one of net.connect. */
void mfox_net_writer_drop(void *writer) {
    NetWriter *w = writer;
    if (!w || atomic_fetch_sub(&w->refs, 1) != 1) return;
    NetConn *c = w->c;
    pthread_mutex_lock(&w->lock);
    if (!w->closed && w->out_len > 0) net_writer_send(w);
    bool unread = w->error && !w->reported;
    int e = w->error;
    pthread_mutex_unlock(&w->lock);
    if (unread) {
        if (c->served) {
            flockfile(stderr);
            fflush(stdout);
            fprintf(stderr, "net: %s: %s\n", c->remote, net_reason(e));
            funlockfile(stderr);
        } else {
            const char *m = net_keep_text(c->remote, net_reason(e));
            size_t size = strlen(m) + 96;
            char *message = malloc(size);
            if (!message) out_of_memory();
            snprintf(message, size, "this writer had an error that was never read (read it with flush or close): %s", m);
            mfox_panic(c->at.file, c->at.line, c->at.column, message);
        }
    }
    pthread_mutex_destroy(&w->lock);
    free(w->out);
    free(w);
    net_release(c);
}

/* net.connect: the first address of host that accepts, within 30 s in all; NULL on a failure, whose
   message is net_text ("example.com:80: connection refused"). The caller's place is added by the
   compiler (the place of a panic when the Conn is freed). */
void *mfox_net_connect(const char *host, int64_t port, const char *file, int64_t line, int64_t column) {
    char *name = net_address(host, port);
    char service[32];
    snprintf(service, sizeof service, "%lld", (long long)port);
    struct addrinfo hints = {0}, *list = NULL;
    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM;
    int g = getaddrinfo(host, service, &hints, &list);
    if (g != 0) {
        net_keep_text(name, net_lookup_reason(g));
        free(name);
        return NULL;
    }
    struct timespec t0;
    clock_gettime(CLOCK_MONOTONIC, &t0);
    int last = ECONNREFUSED;
    for (struct addrinfo *a = list; a; a = a->ai_next) {
        int fd = socket(a->ai_family, a->ai_socktype | SOCK_CLOEXEC, a->ai_protocol);
        if (fd < 0) {
            last = errno;
            continue;
        }
        net_blocking(fd, false);
        int e = 0;
        if (connect(fd, a->ai_addr, a->ai_addrlen) != 0) {
            e = errno;
            if (e == EINPROGRESS || e == EINTR) {
                struct timespec t1;
                clock_gettime(CLOCK_MONOTONIC, &t1);
                double left = 30.0 - ((double)(t1.tv_sec - t0.tv_sec) + (double)(t1.tv_nsec - t0.tv_nsec) / 1e9);
                e = left > 0 ? net_wait(fd, POLLOUT, left) : ETIMEDOUT;
                if (!e) {
                    socklen_t n = sizeof e;
                    if (getsockopt(fd, SOL_SOCKET, SO_ERROR, &e, &n) != 0) e = errno;
                }
            }
        }
        if (e) {
            close(fd);
            last = e;
            continue;
        }
        net_blocking(fd, true);
        char *remote = net_peer(a->ai_addr, a->ai_addrlen);
        freeaddrinfo(list);
        free(name);
        return net_conn_new(fd, remote, (Place){file, line, column}, false);
    }
    freeaddrinfo(list);
    net_keep_text(name, net_reason(last));
    free(name);
    return NULL;
}

const char *mfox_net_failure(void) { return net_text ? net_text : ""; }

/* ---------- net.Listener: shared by its copies (it is Sendable), like a Channel. A name listens on
   each of its addresses ("localhost": ::1 and 127.0.0.1), with the same port. */

#define NET_SOCKETS 8

typedef struct {
    _Atomic int64_t refs;
    int fds[NET_SOCKETS];
    int count;
    int64_t port;
    int wake[2];                /* written once by close: wakes every thread waiting in accept */
    pthread_mutex_t lock;       /* guards closed, and the sockets between the test of closed and accept */
    bool closed;
} NetListener;

/* shutdown first: a socket that another thread polls stays alive after close until that poll
   returns, and would still accept connections meanwhile; shutdown stops the listening at once. */
static void net_close_all(int *fds, int count) {
    for (int i = 0; i < count; i++) {
        shutdown(fds[i], SHUT_RDWR);
        close(fds[i]);
    }
}

/* net.listen on port 0: the port the system chose for the first address may be taken on a next one
   (localhost: ::1, then 127.0.0.1). Everything is closed, and the whole listen is tried again with
   a new port, at most LISTEN_TRIES times (§13.6). A precise port is tried once. */
#define LISTEN_TRIES 10

/* For the tests only: MFOX_TEST_LISTEN_TAKEN=N makes the last address answer EADDRINUSE in the
   first N tries of each net.listen on port 0, as if the port chosen were taken there. */
static int listen_taken_tries(void) {
    const char *v = getenv("MFOX_TEST_LISTEN_TAKEN");
    return v ? atoi(v) : 0;
}

/* One try: every address of list bound to port (0: the port the system chooses for the first
   address, then the same for the others). The sockets in fds and their count; 0 after a failure,
   every socket closed, its errno in *error. */
static int net_listen_try(struct addrinfo *list, int64_t port, bool taken, int fds[NET_SOCKETS], int64_t *real, int *error) {
    int addresses = 0;
    for (struct addrinfo *a = list; a && addresses < NET_SOCKETS; a = a->ai_next) addresses++;
    int count = 0;
    int index = 0;
    int last = EADDRNOTAVAIL;
    *real = port;
    for (struct addrinfo *a = list; a && index < NET_SOCKETS; a = a->ai_next, index++) {
        if (a->ai_family == AF_INET) ((struct sockaddr_in *)a->ai_addr)->sin_port = htons((uint16_t)*real);
        else if (a->ai_family == AF_INET6) ((struct sockaddr_in6 *)a->ai_addr)->sin6_port = htons((uint16_t)*real);
        int fd = socket(a->ai_family, a->ai_socktype | SOCK_CLOEXEC, a->ai_protocol);
        if (fd < 0) {
            last = errno;
            continue;
        }
        int one = 1;
        setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &one, sizeof one);
        if (a->ai_family == AF_INET6) {
            /* "::" alone takes IPv4 too; next to an IPv4 address of the same name, IPv6 only */
            int only = list->ai_next != NULL;
            setsockopt(fd, IPPROTO_IPV6, IPV6_V6ONLY, &only, sizeof only);
        }
        bool failed = false;
        if (taken && index == addresses - 1) {
            last = EADDRINUSE;          /* the test's port taken on the last address */
            failed = true;
        } else if (bind(fd, a->ai_addr, a->ai_addrlen) != 0 || listen(fd, 128) != 0) {
            last = errno;
            failed = true;
        }
        if (failed) {
            close(fd);
            if (last == EADDRINUSE) {        /* the port is taken on one address: taken */
                net_close_all(fds, count);
                count = 0;
                break;
            }
            continue;
        }
        net_blocking(fd, false);        /* two threads woken for one connection: one gets EAGAIN */
        if (*real == 0) {               /* port 0: the one chosen for the first address, for all */
            struct sockaddr_storage bound;
            socklen_t n = sizeof bound;
            if (getsockname(fd, (struct sockaddr *)&bound, &n) == 0) {
                if (bound.ss_family == AF_INET) *real = ntohs(((struct sockaddr_in *)&bound)->sin_port);
                else if (bound.ss_family == AF_INET6) *real = ntohs(((struct sockaddr_in6 *)&bound)->sin6_port);
            }
        }
        fds[count++] = fd;
    }
    *error = last;
    return count;
}

/* net.listen: every address of host, bound to the same port; NULL on a failure (message: net_text). */
void *mfox_net_listen(const char *host, int64_t port) {
    char *name = net_address(host, port);
    struct addrinfo hints = {0}, *list = NULL;
    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM;
    hints.ai_flags = AI_PASSIVE;
    char service[32];
    snprintf(service, sizeof service, "%lld", (long long)port);
    int g = getaddrinfo(host, service, &hints, &list);
    if (g != 0) {
        net_keep_text(name, net_lookup_reason(g));
        free(name);
        return NULL;
    }
    int fds[NET_SOCKETS];
    int count = 0;
    int last = EADDRNOTAVAIL;
    int64_t real = port;
    int taken = port == 0 ? listen_taken_tries() : 0;
    int tries = 0;
    do {
        count = net_listen_try(list, port, tries < taken, fds, &real, &last);
        tries++;
    } while (count == 0 && last == EADDRINUSE && port == 0 && tries < LISTEN_TRIES);
    freeaddrinfo(list);
    if (count == 0) {
        if (last == EADDRINUSE && port == 0) {
            char reason[96];
            snprintf(reason, sizeof reason, "%s (on each of %d tries, each with a new port)", net_reason(last), LISTEN_TRIES);
            net_keep_text(name, reason);
        } else {
            net_keep_text(name, net_reason(last));
        }
        free(name);
        return NULL;
    }
    int wake[2];
    if (pipe2(wake, O_CLOEXEC) != 0) {  /* no descriptor left for it: an error, as for a socket */
        int e = errno;
        net_close_all(fds, count);
        net_keep_text(name, net_reason(e));
        free(name);
        return NULL;
    }
    free(name);
    NetListener *l = calloc(1, sizeof *l);
    if (!l) out_of_memory();
    atomic_init(&l->refs, 1);
    memcpy(l->fds, fds, sizeof fds);
    l->count = count;
    l->port = real;
    l->wake[0] = wake[0];
    l->wake[1] = wake[1];
    pthread_mutex_init(&l->lock, NULL);
    return l;
}

int64_t mfox_net_port(void *listener) { return ((NetListener *)listener)->port; }

void mfox_net_listener_share(void *listener) { atomic_fetch_add(&((NetListener *)listener)->refs, 1); }

/* Stops the server: the socket is closed at once (a new connection is refused); serve accepts no
   more connections, waits for those running, and returns. A second close does nothing. */
void mfox_net_listener_close(void *listener) {
    NetListener *l = listener;
    pthread_mutex_lock(&l->lock);
    if (!l->closed) {
        l->closed = true;
        net_close_all(l->fds, l->count);
        char x = 1;
        if (write(l->wake[1], &x, 1) < 0) { /* the pipe is empty: cannot fail */ }
    }
    pthread_mutex_unlock(&l->lock);
}

void mfox_net_listener_drop(void *listener) {
    NetListener *l = listener;
    if (!l || atomic_fetch_sub(&l->refs, 1) != 1) return;
    if (!l->closed) net_close_all(l->fds, l->count);
    close(l->wake[0]);
    close(l->wake[1]);
    pthread_mutex_destroy(&l->lock);
    free(l);
}

/* What serve shares with the thread waiting in accept. */
typedef struct {
    NetListener *l;
    Place at;                   /* the place of serve */
    pthread_mutex_t lock;
    pthread_cond_t cv;
    int status;                 /* 0: waiting, 1: a connection accepted, 2: stopped */
    bool starved;               /* accept lacks files or memory: said once, until a connection is accepted */
} ServeState;

static void serve_signal(ServeState *st, int status) {
    pthread_mutex_lock(&st->lock);
    st->status = status;
    pthread_cond_signal(&st->cv);
    pthread_mutex_unlock(&st->lock);
}

/* In a connection thread: waits for a connection; NULL once the server is closed. Tells serve at
   once, which starts the thread of the next one. */
void *mfox_net_accept(void *state) {
    ServeState *st = state;
    NetListener *l = st->l;
    for (;;) {
        struct pollfd p[NET_SOCKETS + 1];
        for (int i = 0; i < l->count; i++) p[i] = (struct pollfd){.fd = l->fds[i], .events = POLLIN};
        p[l->count] = (struct pollfd){.fd = l->wake[0], .events = POLLIN};
        /* the wake pipe stays readable once written: a socket closed (or its number reused) during
           the poll only wakes it, and closed is tested again under the lock */
        poll(p, (nfds_t)l->count + 1, -1);
        pthread_mutex_lock(&l->lock);
        if (l->closed) {
            pthread_mutex_unlock(&l->lock);
            serve_signal(st, 2);
            return NULL;
        }
        struct sockaddr_storage a;
        socklen_t n = sizeof a;
        int fd = -1;
        for (int i = 0; i < l->count && fd < 0; i++) {
            n = sizeof a;
            if (p[i].revents) fd = accept4(l->fds[i], (struct sockaddr *)&a, &n, SOCK_CLOEXEC);       /* non-blocking: never waits here */
        }
        pthread_mutex_unlock(&l->lock);
        if (fd < 0) {
            int e = errno;
            if (e == EMFILE || e == ENFILE || e == ENOBUFS || e == ENOMEM) {
                /* the clients wait in the queue of the system, or are refused once it is full: said on
                   stderr once for each episode, not at each try. One thread accepts at a time. */
                if (!st->starved) {
                    st->starved = true;
                    flockfile(stderr);
                    fflush(stdout);
                    fprintf(stderr, "net: accept: %s (waiting)\n", net_reason(e));
                    funlockfile(stderr);
                }
                struct timespec pause = {0, 50 * 1000 * 1000};     /* wait for some to close */
                nanosleep(&pause, NULL);
            }
            continue;                   /* EAGAIN (another thread took it), ECONNABORTED, EINTR… */
        }
        st->starved = false;
        net_blocking(fd, true);
        NetConn *c = net_conn_new(fd, net_peer((struct sockaddr *)&a, n), st->at, true);
        serve_signal(st, 1);
        return c;
    }
}

/* In a connection thread, when the function has returned (error: its error, or NULL; given): the
   error, then an error of the connection never returned, written on stderr with the address of
   the client; the connection is closed. The server goes on. */
void mfox_net_served(void *conn, void *error) {
    NetConn *c = conn;
    if (error) {
        const MfoxStr *m = error_message(error);
        size_t k = strlen(c->remote);
        bool named = (size_t)m->len > k + 1 && memcmp(m->bytes, c->remote, k) == 0 && m->bytes[k] == ':';
        flockfile(stderr);
        fflush(stdout);
        fputs("net: ", stderr);
        if (!named) fprintf(stderr, "%s: ", c->remote);
        fwrite(m->bytes, 1, (size_t)m->len, stderr);
        fputc('\n', stderr);
        funlockfile(stderr);
        mfox_release(error);
    }
    net_shut(c);
    if (c->error && !c->reported) {
        c->reported = true;
        flockfile(stderr);
        fflush(stdout);
        fprintf(stderr, "net: %s: %s\n", c->remote, net_reason(c->error));
        funlockfile(stderr);
    }
}

typedef void *(*CopyEnv)(void *env);

/* l.serve(f): a thread per connection, which waits in accept, then runs f; the next one starts as
   soon as a connection is accepted. Returns once the server is closed and every connection has
   ended. copy: makes the copy of env given to each thread (NULL: env is NULL, nothing captured). */
void mfox_net_serve(void *listener, void *fn, void *env, CopyEnv copy, ThreadEntry entry, const char *file, int64_t line,
                    int64_t column) {
    NetListener *l = listener;
    pthread_mutex_lock(&l->lock);
    bool closed = l->closed;
    pthread_mutex_unlock(&l->lock);
    if (closed) return;
    atomic_fetch_add(&l->refs, 1);
    ServeState st = {.l = l, .at = {file, line, column}};
    pthread_mutex_init(&st.lock, NULL);
    pthread_cond_init(&st.cv, NULL);
    ThreadCore **threads = NULL;
    size_t count = 0, cap = 0;
    for (;;) {
        void *e = copy ? copy(env) : NULL;
        st.status = 0;
        if (count == cap) {
            cap = cap ? cap * 2 : 16;
            ThreadCore **t = realloc(threads, cap * sizeof *t);
            if (!t) out_of_memory();
            threads = t;
        }
        threads[count++] = thread_begin(fn, e, entry, sizeof(void *), NULL, 0, file, line, column, &st);
        pthread_mutex_lock(&st.lock);
        while (st.status == 0) pthread_cond_wait(&st.cv, &st.lock);
        int status = st.status;
        pthread_mutex_unlock(&st.lock);
        if (status == 2) break;
        /* the connections that have ended: their threads are freed */
        size_t kept = 0;
        for (size_t i = 0; i < count; i++) {
            pthread_mutex_lock(&sched);
            bool done = threads[i]->done;
            pthread_mutex_unlock(&sched);
            if (done && i + 1 < count) mfox_thread_drop(threads[i]);
            else threads[kept++] = threads[i];
        }
        count = kept;
    }
    for (size_t i = 0; i < count; i++) mfox_thread_drop(threads[i]);
    free(threads);
    pthread_cond_destroy(&st.cv);
    pthread_mutex_destroy(&st.lock);
    mfox_net_listener_drop(l);
}

/* ---------- mfox test (§16.5) ---------- */

/* The main of a test file runs each test in a process of its own (fork): a panic there ends that
   test only. mfox test gives two arguments: the file where the counts go ("passed failed"), and
   "text" or "json". A failure is written by the process of the test, a success by the parent (with
   --json only). */
static const char *test_report;     /* NULL: the executable was run by hand, it writes the counts */
static int64_t tests_passed, tests_failed;
static struct { const char *file; int64_t line; } test_site;   /* the last try or return of the test */
/* mfox test --timeout (§16.5): the limit of each test in seconds (0: none), its text for the
   message, and the pipe where the pid of the test running goes (0 once it has ended), so that mfox
   test, if it is stopped, kills the process group of that test too. With a limit, each test is
   the leader of a process group, with the programs it starts: they are killed with it. */
static double test_timeout;
static const char *test_timeout_text;
static int test_groups_fd = -1;
/* mfox test --only (§16.5): the texts, one per line; a test runs if its name contains one of them
   (NULL: every test). */
static const char *test_only;

static void json_text(FILE *out, const char *s, size_t n) {
    fputc('"', out);
    for (size_t k = 0; k < n; k++) {
        unsigned char c = (unsigned char)s[k];
        if (c == '"' || c == '\\') fprintf(out, "\\%c", c);
        else if (c == '\n') fputs("\\n", out);
        else if (c == '\t') fputs("\\t", out);
        else if (c < 0x20) fprintf(out, "\\u%04x", c);
        else fputc(c, out);
    }
    fputc('"', out);
}

static void test_result(const char *name, const char *file, int64_t line, const char *status) {
    fputs("{\"kind\":\"test\",\"file\":", stdout);
    json_text(stdout, file, strlen(file));
    printf(",\"line\":%lld,\"name\":", (long long)line);
    json_text(stdout, name, strlen(name));
    printf(",\"status\":\"%s\",\"message\":", status);
}

/* "FAIL file:line: test_name: message", or its JSON line. */
static void test_failure(const char *name, const char *file, int64_t line, const char *what, const char *message, size_t len) {
    fflush(stdout);
    if (test_json) {
        test_result(name, file, line, "failed");
        size_t w = strlen(what);
        char *both = malloc(w + len + 1);
        if (both) {
            memcpy(both, what, w);
            memcpy(both + w, message, len);
            json_text(stdout, both, w + len);
            free(both);
        } else {
            json_text(stdout, message, len);
        }
        fputs("}\n", stdout);
    } else {
        printf("FAIL %s:%lld: %s: %s", file, (long long)line, name, what);
        fwrite(message, 1, len, stdout);
        fputc('\n', stdout);
    }
    fflush(stdout);
}

void mfox_test_begin(void) {
    if (arg_count >= 3) {
        test_report = arguments[1];
        test_json = strcmp(arguments[2], "json") == 0;
    }
    if (arg_count >= 4) {
        char *end = NULL;
        double t = strtod(arguments[3], &end);
        if (end != arguments[3] && *end == 0 && t > 0 && isfinite(t)) {
            test_timeout = t > 1e9 ? 1e9 : t;      /* as mfox test allows: test_wait counts in int64_t ns */
            test_timeout_text = arguments[3];
        }
    }
    if (arg_count >= 5 && test_timeout > 0) {
        test_groups_fd = atoi(arguments[4]);
        if (test_groups_fd >= 0 && fcntl(test_groups_fd, F_SETFD, FD_CLOEXEC) < 0) test_groups_fd = -1;   /* not for os.run */
    }
    if (arg_count >= 6 && arguments[5][0]) test_only = arguments[5];
}

/* The name of the test contains one of the texts of --only (each on its own line). */
static bool test_selected(const char *name) {
    if (!test_only) return true;
    const char *p = test_only;
    while (*p) {
        const char *end = strchr(p, '\n');
        size_t n = end ? (size_t)(end - p) : strlen(p);
        for (const char *q = name; *q; q++)
            if (strncmp(q, p, n) == 0) return true;
        if (!end) break;
        p = end + 1;
    }
    return false;
}

static void test_group_note(pid_t pid) {
    if (test_groups_fd >= 0 && write(test_groups_fd, &pid, sizeof pid) < 0) {}
}

/* The monotonic clock in nanoseconds: integers only, so that the runtime, linked into every
   program, does not need libm (tests/ll and the seed link without -lm). */
static int64_t now_nanoseconds(void) {
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (int64_t)t.tv_sec * 1000000000 + t.tv_nsec;
}

/* Waits for the process of a test; with a limit, kills its process group once the limit is
   passed. false if it was killed for that. */
static bool test_wait(pid_t pid, int *status) {
    if (test_timeout <= 0) {
        while (waitpid(pid, status, 0) < 0 && errno == EINTR) {}
        return true;
    }
    /* at most 1e9 seconds (checked by mfox test): 1e18 nanoseconds fit in an int64_t */
    int64_t end = now_nanoseconds() + (int64_t)(test_timeout * 1e9);
    int fd = (int)syscall(SYS_pidfd_open, pid, 0);   /* readable once the process ends (Linux 5.3) */
    bool in_time = true;
    for (;;) {
        pid_t r = waitpid(pid, status, WNOHANG);
        if (r == pid || (r < 0 && errno != EINTR)) break;
        int64_t left = end - now_nanoseconds();
        if (left <= 0) {
            kill(-pid, SIGKILL);     /* the test and the programs it started */
            kill(pid, SIGKILL);
            while (waitpid(pid, status, 0) < 0 && errno == EINTR) {}
            in_time = false;
            break;
        }
        int64_t ms = (left + 999999) / 1000000;      /* rounded up: never wakes up early */
        if (fd >= 0) {
            struct pollfd w = {.fd = fd, .events = POLLIN};
            poll(&w, 1, ms > 1000000 ? 1000000 : (int)ms);
        } else {
            struct timespec nap = {0, 10000000};     /* no pidfd: looked at every 10 ms */
            if (ms < 10) nap.tv_nsec = (long)ms * 1000000;
            nanosleep(&nap, NULL);
        }
    }
    if (fd >= 0) close(fd);
    return in_time;
}

void mfox_test_site(const char *file, int64_t line, int64_t column) {
    (void)column;
    test_site.file = file;
    test_site.line = line;
}

/* true in the process of the test, which then runs it; false in the parent, once it has ended. */
bool mfox_test_start(const char *name, const char *file, int64_t line, int64_t column) {
    (void)column;
    if (!test_selected(name)) return false;    /* left out by --only: not counted */
    fflush(NULL);
    pid_t parent = getpid();
    pid_t pid = fork();
    if (pid == 0) {
        /* The process of the test ends with its parent, even one killed by SIGKILL: no test keeps
           running once mfox test, or the executable, has stopped. The parent may already be gone. */
        prctl(PR_SET_PDEATHSIG, SIGKILL);
        if (getppid() != parent) _exit(MFOX_PANIC_CODE);
        if (test_timeout > 0) setpgid(0, 0);    /* also done by the parent: either may come first */
        test_child.name = name;
        test_child.file = file;
        test_child.line = line;
        overflow_fd = 1;
        if (test_json)
            snprintf(overflow_message, sizeof overflow_message,
                     "{\"kind\":\"test\",\"file\":\"%s\",\"line\":%lld,\"name\":\"%s\",\"status\":\"failed\",\"message\":\"panic: stack overflow\"}\n",
                     file, (long long)line, name);
        else
            snprintf(overflow_message, sizeof overflow_message, "FAIL %s:%lld: %s: panic: stack overflow\n", file, (long long)line, name);
        return true;
    }
    if (pid < 0) {
        const char *why = strerror(errno);
        tests_failed++;
        test_failure(name, file, line, "cannot start its process: ", why, strlen(why));
        return false;
    }
    if (test_timeout > 0) {
        setpgid(pid, pid);
        test_group_note(pid);
    }
    int status = 0;
    bool in_time = test_wait(pid, &status);
    if (test_timeout > 0) test_group_note(0);
    if (!in_time) {
        tests_failed++;
        char why[160];
        snprintf(why, sizeof why, "timed out after %s s (--timeout %s)", test_timeout_text, test_timeout_text);
        test_failure(name, file, line, "", why, strlen(why));
        return false;
    }
    if (WIFEXITED(status) && WEXITSTATUS(status) == 0) {
        tests_passed++;
        if (test_json) {
            test_result(name, file, line, "passed");
            fputs("null}\n", stdout);
            fflush(stdout);
        }
        return false;
    }
    tests_failed++;
    if (WIFSIGNALED(status)) {
        char why[64];
        snprintf(why, sizeof why, "stopped by signal %d", WTERMSIG(status));
        test_failure(name, file, line, "", why, strlen(why));
    } else if (WEXITSTATUS(status) != 1 && WEXITSTATUS(status) != MFOX_PANIC_CODE) {
        char why[64];
        snprintf(why, sizeof why, "its process ended with code %d", WEXITSTATUS(status));
        test_failure(name, file, line, "", why, strlen(why));
    }
    return false;
}

/* The end of the test, in its process: error NULL, it passed; otherwise its failure, at the last
   try or return of the test. */
_Noreturn void mfox_test_end(const void *error) {
    if (error) {
        const MfoxStr *m = error_message(error);
        const char *file = test_site.file ? test_site.file : test_child.file;
        int64_t line = test_site.file ? test_site.line : test_child.line;
        test_failure(test_child.name, file, line, "", m->bytes, (size_t)m->len);
        fflush(NULL);
        _Exit(1);
    }
    fflush(NULL);
    _Exit(0);
}

/* mfox test itself: runs the executable of a test file, `exe file report mode`, and waits for it.
   The executable ends with mfox test (PR_SET_PDEATHSIG), and so do its tests: nothing keeps
   running if mfox test is stopped, even by SIGKILL. On SIGINT or SIGTERM during the run, the
   executable is killed, and mfox_test_interrupted gives the signal. Returns the exit code of the
   executable (128 + n if it was stopped by signal n), or -1 if it could not be started
   (mfox_io_error gives the reason). */
static volatile sig_atomic_t test_signal;
static volatile pid_t test_running;
static const char *run_timeout;     /* --timeout, as written by mfox (NULL: none) */
static const char *run_only = "";   /* --only, the texts one per line ("": none) */
static volatile int run_groups = -1; /* the read end of the pipe of the test pids (--timeout) */

/* The process group of the test running, from the pipe where the executable writes its pid (0
   once it has ended): killed with the executable when mfox test is stopped. */
static void kill_test_group(void) {
    if (run_groups < 0) return;
    pid_t p, last = 0;
    while (read(run_groups, &p, sizeof p) == (ssize_t)sizeof p) last = p;
    if (last > 0) kill(-last, SIGKILL);
}

static void on_test_signal(int sig) {
    test_signal = sig;
    if (test_running > 0) kill(test_running, SIGKILL);
    kill_test_group();
}

/* mfox test --timeout <seconds>: given to each executable that follows; "0" or NULL: no limit. */
void mfox_test_timeout(const char *seconds) {
    run_timeout = seconds && strcmp(seconds, "0") != 0 ? strdup(seconds) : NULL;
}

/* mfox test --only: the texts, one per line, given to each executable that follows. */
void mfox_test_only(const char *texts) {
    run_only = strdup(texts ? texts : "");
}

int64_t mfox_test_run(const char *exe, const char *file, const char *report, const char *mode) {
    static const int stops[2] = {SIGINT, SIGTERM};
    struct sigaction handler, previous[2];
    memset(&handler, 0, sizeof handler);
    handler.sa_handler = on_test_signal;
    sigemptyset(&handler.sa_mask);
    sigset_t block, mask;
    sigemptyset(&block);
    for (int k = 0; k < 2; k++) {
        sigaction(stops[k], NULL, &previous[k]);
        if (previous[k].sa_handler != SIG_IGN) sigaction(stops[k], &handler, NULL); /* nohup: ignored */
        sigaddset(&block, stops[k]);
    }
    fflush(NULL);
    sigprocmask(SIG_BLOCK, &block, &mask);   /* the handler sees the pid of the child, or no child */
    int failure[2];                          /* the errno of a failed execv; closed by a good one */
    if (pipe2(failure, O_CLOEXEC) < 0) {
        io_errno = errno;
        sigprocmask(SIG_SETMASK, &mask, NULL);
        for (int k = 0; k < 2; k++) sigaction(stops[k], &previous[k], NULL);
        return -1;
    }
    int groups[2] = {-1, -1};               /* the pids of the tests, with --timeout */
    if (run_timeout && pipe2(groups, O_CLOEXEC | O_NONBLOCK) < 0) groups[0] = groups[1] = -1;
    char fd_text[16];
    snprintf(fd_text, sizeof fd_text, "%d", groups[1]);
    pid_t parent = getpid();
    pid_t pid = fork();
    if (pid == 0) {
        close(failure[0]);
        for (int k = 0; k < 2; k++) sigaction(stops[k], &previous[k], NULL);
        sigprocmask(SIG_SETMASK, &mask, NULL);
        prctl(PR_SET_PDEATHSIG, SIGKILL);    /* kept by execv */
        if (getppid() != parent) _exit(127);
        if (groups[1] >= 0) fcntl(groups[1], F_SETFD, 0);   /* kept by execv: the executable writes there */
        /* file report mode timeout groups only: each in its place ("0", "-1", "" when absent) */
        char *argv[] = {(char *)file, (char *)report, (char *)mode, (char *)(run_timeout ? run_timeout : "0"), fd_text, (char *)run_only, NULL};
        execv(exe, argv);
        int e = errno;
        if (write(failure[1], &e, sizeof e) < 0) {}
        _exit(127);
    }
    int64_t code = -1;
    if (groups[1] >= 0) close(groups[1]);
    if (pid < 0) {
        io_errno = errno;
        if (groups[0] >= 0) close(groups[0]);
    } else {
        test_running = pid;
        run_groups = groups[0];
        if (test_signal) {
            kill(pid, SIGKILL);
            kill_test_group();
        }
    }
    sigprocmask(SIG_SETMASK, &mask, NULL);
    close(failure[1]);
    if (pid > 0) {
        int e = 0;
        ssize_t n;
        while ((n = read(failure[0], &e, sizeof e)) < 0 && errno == EINTR) {}
        int status = 0;
        while (waitpid(pid, &status, 0) < 0 && errno == EINTR) {}
        sigprocmask(SIG_BLOCK, &block, NULL);
        test_running = 0;
        if (test_signal) kill_test_group();    /* a test pid written after the signal came */
        if (run_groups >= 0) close(run_groups);
        run_groups = -1;
        sigprocmask(SIG_SETMASK, &mask, NULL);
        if (WIFEXITED(status)) code = WEXITSTATUS(status);
        else if (WIFSIGNALED(status)) code = 128 + WTERMSIG(status);
        if (n == (ssize_t)sizeof e) {
            io_errno = e;
            code = -1;
        }
    }
    close(failure[0]);
    for (int k = 0; k < 2; k++) sigaction(stops[k], &previous[k], NULL);
    return code;
}

/* The signal (SIGINT or SIGTERM) that stopped the last run of mfox_test_run, or 0. */
int32_t mfox_test_interrupted(void) {
    return test_signal;
}

/* mfox test stops as an interrupted program does: by the signal itself, which the shell shows as
   128 + n. */
_Noreturn void mfox_test_stop(int32_t sig) {
    fflush(NULL);
    signal(sig, SIG_DFL);
    sigset_t s;
    sigemptyset(&s);
    sigaddset(&s, sig);
    sigprocmask(SIG_UNBLOCK, &s, NULL);
    raise(sig);
    _exit(128 + sig);
}

/* mfox test --jobs <n> (§16.5): each test file in a process of its own, a fork of mfox test, whose
   output goes into files; mfox test writes them in the order of the files. The children end with
   mfox test (PR_SET_PDEATHSIG). On SIGINT or SIGTERM, mfox test sends the signal to each child,
   which stops its tests as mfox test does, then mfox_test_interrupted gives it. */
#define MAX_JOBS 1024
static volatile pid_t jobs_running[MAX_JOBS];
static bool jobs_handled;

static void on_jobs_signal(int sig) {
    test_signal = sig;
    for (int k = 0; k < MAX_JOBS; k++)
        if (jobs_running[k] > 0) kill(jobs_running[k], sig);
}

/* Standard output and standard error are the same file (a terminal, or 2>&1): the output of a
   child then goes into a single file, in the order it was written. */
int32_t mfox_test_same_output(void) {
    struct stat a, b;
    if (fstat(1, &a) < 0 || fstat(2, &b) < 0) return 0;
    return a.st_dev == b.st_dev && a.st_ino == b.st_ino;
}

/* The number of processors online (--jobs 0). */
int64_t mfox_test_processors(void) {
    long n = sysconf(_SC_NPROCESSORS_ONLN);
    return n > 0 ? n : 1;
}

/* A child for one file: 0 in the child, whose standard output goes to out and its standard error
   to err (to out when err is ""); its pid in mfox test; -1 if it cannot be started. */
int64_t mfox_test_spawn(const char *out, const char *err) {
    static const int stops[2] = {SIGINT, SIGTERM};
    if (!jobs_handled) {
        jobs_handled = true;
        struct sigaction handler, previous;
        memset(&handler, 0, sizeof handler);
        handler.sa_handler = on_jobs_signal;
        sigemptyset(&handler.sa_mask);
        for (int k = 0; k < 2; k++) {
            sigaction(stops[k], NULL, &previous);
            if (previous.sa_handler != SIG_IGN) sigaction(stops[k], &handler, NULL);
        }
    }
    int slot = -1;
    for (int k = 0; k < MAX_JOBS && slot < 0; k++)
        if (jobs_running[k] == 0) slot = k;
    if (slot < 0) return -1;
    fflush(NULL);
    sigset_t block, mask;
    sigemptyset(&block);
    for (int k = 0; k < 2; k++) sigaddset(&block, stops[k]);
    sigprocmask(SIG_BLOCK, &block, &mask);   /* the handler sees the pid of the child, or no child */
    pid_t parent = getpid();
    pid_t pid = fork();
    if (pid == 0) {
        prctl(PR_SET_PDEATHSIG, SIGKILL);
        if (getppid() != parent) _exit(127);
        for (int k = 0; k < 2; k++) {
            struct sigaction previous;
            sigaction(stops[k], NULL, &previous);
            if (previous.sa_handler != SIG_IGN) signal(stops[k], SIG_DFL);
        }
        for (int k = 0; k < MAX_JOBS; k++) jobs_running[k] = 0;
        sigprocmask(SIG_SETMASK, &mask, NULL);
        int o = open(out, O_WRONLY | O_CREAT | O_TRUNC | O_CLOEXEC, 0600);
        int e = err[0] ? open(err, O_WRONLY | O_CREAT | O_TRUNC | O_CLOEXEC, 0600) : o;
        if (o < 0 || e < 0) _exit(127);
        dup2(o, 1);
        dup2(e, 2);
        return 0;
    }
    if (pid > 0) jobs_running[slot] = pid;
    sigprocmask(SIG_SETMASK, &mask, NULL);
    if (pid < 0) {
        io_errno = errno;
        return -1;
    }
    if (test_signal) kill(pid, test_signal);
    return pid;
}

/* Waits for a child of mfox_test_spawn: its pid (-1: none is left). */
int64_t mfox_test_reap(void) {
    for (;;) {
        bool any = false;
        for (int k = 0; k < MAX_JOBS; k++)
            if (jobs_running[k] > 0) any = true;
        if (!any) return -1;
        int status;
        pid_t pid = waitpid(-1, &status, 0);
        if (pid < 0 && errno == EINTR) continue;
        if (pid < 0) return -1;
        for (int k = 0; k < MAX_JOBS; k++) {
            if (jobs_running[k] == pid) {
                jobs_running[k] = 0;
                return pid;
            }
        }
    }
}

/* The end of a child of mfox_test_spawn. */
_Noreturn void mfox_test_exit(void) {
    fflush(NULL);
    _exit(0);
}

/* Writes the bytes of the file at path to standard output (fd 1) or standard error (fd 2). */
void mfox_test_copy(const char *path, int32_t fd) {
    int in = open(path, O_RDONLY | O_CLOEXEC);
    if (in < 0) return;
    fflush(NULL);
    char buffer[65536];
    ssize_t n;
    while ((n = read(in, buffer, sizeof buffer)) > 0 || (n < 0 && errno == EINTR)) {
        for (ssize_t done = 0; n > 0 && done < n;) {
            ssize_t w = write(fd, buffer + done, (size_t)(n - done));
            if (w < 0 && errno == EINTR) continue;
            if (w < 0) break;
            done += w;
        }
    }
    close(in);
}

int32_t mfox_test_finish(void) {
    if (test_report) {
        FILE *f = fopen(test_report, "we");
        if (f) {
            fprintf(f, "%lld %lld\n", (long long)tests_passed, (long long)tests_failed);
            fclose(f);
        }
    } else if (!test_json) {
        printf("%lld passed, %lld failed\n", (long long)tests_passed, (long long)tests_failed);
    }
    fflush(stdout);
    return tests_failed > 0 ? 1 : 0;
}

/* ---------- The terminal: the C part of the term module (lib/term.mfox, §13.8) ----------
   read_key puts the terminal in raw mode for one read only: no echo, no line (ICANON), no flow
   control (IXON), Enter as '\r' (ICRNL off), but the signals kept (ISIG): Ctrl+C still stops the
   program. The terminal is put back as it was after the read, and also when the program stops
   meanwhile: a panic in another thread (stop), a stack overflow, a signal (SIGINT, SIGTERM, SIGHUP,
   SIGQUIT: put back, then the signal again with its previous action), Ctrl+Z (put back while the
   program is stopped, raw again when it goes on). One read at a time: the others wait. Only the
   input must be a terminal: the output may be redirected. */

static struct termios term_saved;              /* the terminal before the read */
static volatile sig_atomic_t term_raw;         /* 1 while a read holds the raw mode */
static struct termios term_raw_mode;
static pthread_mutex_t term_lock = PTHREAD_MUTEX_INITIALIZER;
static const int term_signals[] = {SIGINT, SIGTERM, SIGHUP, SIGQUIT, SIGTSTP, SIGCONT};
#define TERM_SIGNALS ((int)(sizeof term_signals / sizeof term_signals[0]))
static struct sigaction term_previous[TERM_SIGNALS];
static TLS int32_t term_char = -1;             /* the character of the last key, -1: none */

/* Async-signal-safe: tcsetattr and sig_atomic_t only. */
static void term_restore(void) {
    if (term_raw) {
        int e = errno;
        tcsetattr(0, TCSANOW, &term_saved);
        term_raw = 0;
        errno = e;
    }
}

static int term_index(int sig) {
    for (int k = 0; k < TERM_SIGNALS; k++)
        if (term_signals[k] == sig) return k;
    return -1;
}

static void on_term_signal(int sig) {
    int e = errno;
    if (sig == SIGCONT) {                       /* going on after Ctrl+Z: raw again */
        if (!term_raw) {
            tcsetattr(0, TCSANOW, &term_raw_mode);
            term_raw = 1;
        }
        errno = e;
        return;
    }
    term_restore();
    int k = term_index(sig);
    if (sig == SIGTSTP) {                       /* stopped as by default, with the terminal put back */
        signal(SIGTSTP, SIG_DFL);
        sigset_t m;
        sigemptyset(&m);
        sigaddset(&m, SIGTSTP);
        raise(SIGTSTP);
        pthread_sigmask(SIG_UNBLOCK, &m, NULL); /* stops here; SIGCONT then makes it raw again */
        if (!term_raw) {                        /* not stopped (an orphaned process group): raw again */
            tcsetattr(0, TCSANOW, &term_raw_mode);
            term_raw = 1;
        }
        struct sigaction a;
        memset(&a, 0, sizeof a);
        a.sa_handler = on_term_signal;
        a.sa_flags = SA_RESTART;
        sigemptyset(&a.sa_mask);
        sigaction(SIGTSTP, &a, NULL);
        errno = e;
        return;
    }
    sigaction(sig, &term_previous[k], NULL);    /* then the signal again, as it was handled before */
    raise(sig);
    errno = e;
}

static void term_handlers(bool on) {
    for (int k = 0; k < TERM_SIGNALS; k++) {
        if (on) {
            sigaction(term_signals[k], NULL, &term_previous[k]);
            if (term_previous[k].sa_handler == SIG_IGN && !(term_previous[k].sa_flags & SA_SIGINFO)) continue;  /* nohup */
            struct sigaction a;
            memset(&a, 0, sizeof a);
            a.sa_handler = on_term_signal;
            a.sa_flags = SA_RESTART;
            sigemptyset(&a.sa_mask);
            sigaction(term_signals[k], &a, NULL);
        } else {
            sigaction(term_signals[k], &term_previous[k], NULL);
        }
    }
}

static bool term_at_exit_set;
static void term_at_exit(void) { term_restore(); }

/* false in the process of a test (§16.5), even when mfox test runs in a terminal. */
int32_t mfox_term_is_terminal(void) { return !test_child.name && isatty(0) && isatty(1); }
int32_t mfox_term_stdout_terminal(void) { return isatty(1); }

/* The size of the terminal of standard output: 0 and its columns and rows, or -1. */
static TLS int64_t term_columns, term_rows;
int32_t mfox_term_size(void) {
    struct winsize w;
    if (!isatty(1) || ioctl(1, TIOCGWINSZ, &w) != 0) return -1;
    term_columns = w.ws_col;
    term_rows = w.ws_row;
    return 0;
}
int64_t mfox_term_columns(void) { return term_columns; }
int64_t mfox_term_rows(void) { return term_rows; }

/* The next byte, waiting at most `ms` milliseconds (-1: no limit): the byte, -1 on a timeout,
   -2 at the end of input, -3 on an error (errno). */
static int term_byte(int ms) {
    for (;;) {
        if (ms >= 0) {
            struct pollfd p = {.fd = 0, .events = POLLIN};
            int r = poll(&p, 1, ms);
            if (r < 0 && errno == EINTR) continue;
            if (r < 0) return -3;
            if (r == 0) return -1;
        }
        unsigned char b;
        ssize_t n = read(0, &b, 1);
        if (n == 1) return b;
        if (n == 0) return -2;
        if (errno != EINTR) return -3;
    }
}

/* The keys, in the order of term.Key. */
enum { K_CHAR, K_UP, K_DOWN, K_LEFT, K_RIGHT, K_ENTER, K_ESCAPE, K_BACKSPACE, K_TAB, K_DELETE, K_HOME,
       K_END, K_PAGE_UP, K_PAGE_DOWN, K_OTHER };

#define TERM_SEQUENCE_MS 50     /* the rest of an escape sequence comes at once: Escape alone if not */

/* After ESC '[' or ESC 'O': reads up to the final byte; the key it names, or K_OTHER (a key with a
   modifier, like Ctrl+Up, "1;5A", is not one of term.Key). */
static int term_sequence(int intro) {
    char params[16];
    int n = 0;
    for (;;) {
        int b = term_byte(TERM_SEQUENCE_MS);
        if (b < 0) return K_OTHER;
        if (b >= 0x40 && b <= 0x7E) {           /* the final byte */
            params[n] = 0;
            if (b == '~') {
                if (strcmp(params, "1") == 0 || strcmp(params, "7") == 0) return K_HOME;
                if (strcmp(params, "4") == 0 || strcmp(params, "8") == 0) return K_END;
                if (strcmp(params, "3") == 0) return K_DELETE;
                if (strcmp(params, "5") == 0) return K_PAGE_UP;
                if (strcmp(params, "6") == 0) return K_PAGE_DOWN;
                return K_OTHER;
            }
            if (n > 0 && !(intro == '[' && strcmp(params, "1") == 0)) return K_OTHER;
            switch (b) {
            case 'A': return K_UP;
            case 'B': return K_DOWN;
            case 'C': return K_RIGHT;
            case 'D': return K_LEFT;
            case 'H': return K_HOME;
            case 'F': return K_END;
            default: return K_OTHER;
            }
        }
        if (n < (int)sizeof params - 1) params[n++] = (char)b;
    }
}

/* The rest of a character of UTF-8 after its first byte: the code point, or -1. */
static int32_t term_utf8(int first) {
    int more = first >= 0xF0 && first <= 0xF4 ? 3 : first >= 0xE0 ? 2 : first >= 0xC2 ? 1 : -1;
    if (first >= 0xF5 || more < 0) return -1;
    int32_t cp = first & (0x3F >> more);
    for (int i = 0; i < more; i++) {
        int b = term_byte(TERM_SEQUENCE_MS);
        if (b < 0 || (b & 0xC0) != 0x80) return -1;
        cp = (cp << 6) | (b & 0x3F);
    }
    static const int32_t least[] = {0, 0x80, 0x800, 0x10000};
    if (cp < least[more] || cp > 0x10FFFF || (cp >= 0xD800 && cp <= 0xDFFF)) return -1;
    return cp;
}

static int term_key(void) {
    term_char = -1;
    int b = term_byte(-1);
    if (b < 0) return b - 1;                    /* -3: the end of input, -4: an error */
    if (b == '\r' || b == '\n') return K_ENTER;
    if (b == '\t') return K_TAB;
    if (b == 127 || b == 8) return K_BACKSPACE;
    if (b == 0x1B) {
        int c = term_byte(TERM_SEQUENCE_MS);
        if (c == -1) return K_ESCAPE;
        if (c < 0) return K_ESCAPE;
        if (c == '[' || c == 'O') return term_sequence(c);
        if (c >= 0x80) term_utf8(c);            /* Alt with a letter: the whole character is read */
        return K_OTHER;
    }
    if (b < 0x20) return K_OTHER;               /* Ctrl with a letter */
    if (b < 0x80) {
        term_char = b;
        return K_CHAR;
    }
    int32_t cp = term_utf8(b);
    if (cp < 0) return K_OTHER;
    term_char = cp;
    return K_CHAR;
}

/* What was written to standard output is sent first. The key (term.Key), its character by
   mfox_term_char; -1: standard input is not a terminal, -3: the end of input, -4: an
   error (errno, its message by mfox_term_message). */
static TLS int term_errno;
int32_t mfox_term_read_key(void) {
    fflush(stdout);
    if (!isatty(0)) return -1;
    pthread_mutex_lock(&term_lock);
    if (!term_at_exit_set) {
        term_at_exit_set = true;
        atexit(term_at_exit);
    }
    struct termios t;
    if (tcgetattr(0, &t) != 0) {
        term_errno = errno;
        pthread_mutex_unlock(&term_lock);
        return -4;
    }
    term_saved = t;
    t.c_lflag &= ~(tcflag_t)(ICANON | ECHO | IEXTEN);
    t.c_iflag &= ~(tcflag_t)(IXON | ICRNL);
    t.c_cc[VMIN] = 1;
    t.c_cc[VTIME] = 0;
    term_raw_mode = t;
    sigset_t all, old;
    sigfillset(&all);
    pthread_sigmask(SIG_BLOCK, &all, &old);     /* no signal between the raw mode and its handlers */
    term_handlers(true);
    tcsetattr(0, TCSANOW, &t);                  /* TCSANOW: the keys typed ahead are kept */
    term_raw = 1;
    pthread_sigmask(SIG_SETMASK, &old, NULL);
    int k = term_key();
    if (k == -4) term_errno = errno;
    pthread_sigmask(SIG_BLOCK, &all, &old);
    term_restore();
    term_handlers(false);
    pthread_sigmask(SIG_SETMASK, &old, NULL);
    pthread_mutex_unlock(&term_lock);
    return k;
}

int32_t mfox_term_char(void) { return term_char; }
const char *mfox_term_message(void) { return strerror(term_errno); }
