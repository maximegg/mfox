/* Runtime of mfox (stage 0). Linked to each compiled program.
   The layout of objects is set here and followed by the produced LLVM IR (codegen.c, spec A.2). */
#ifndef MFOX_RT_H
#define MFOX_RT_H

#include <stdbool.h>
#include <stdint.h>

#define MFOX_PANIC_CODE 101

/* The counted references inside a cell (of an array, a value of a dictionary, an object): their
   number, then their offsets in bytes; NULL: none. A cell of a tuple may hold several (§4.8, A.3). */
typedef const int64_t MfoxRefs;

/* Description of a kind of object (spec A.2, A.5), produced by the compiler for each class and each
   lambda environment:
   - free_contents releases what the object holds when its counter drops to 0;
   - parent is used by "is";
   - refs lists the references of the object that may lead back to it, for the cycle detector
     (§15.2): str fields are left out, a str never holds a reference;
   - interfaces lists the interfaces the class implements, inherited ones included, each with its
     itable (§9.8, A.5): for "x is I" and the conversions that cannot be known at compile time;
   - methods is the vtable (offset 40). */
typedef struct {
    const void *id;           /* the identity of the interface: the address of a constant */
    void *const *itable;
} MfoxImpl;

typedef struct {
    int64_t count;
    MfoxImpl impls[];
} MfoxInterfaces;

typedef struct MfoxClass {
    const char *name;
    void (*free_contents)(void *object);
    const struct MfoxClass *parent;
    MfoxRefs *refs;
    const MfoxInterfaces *interfaces;
    void *methods[];
} MfoxClass;

/* Header of every counted object (16 bytes). A negative counter (-1) marks an immortal object:
   literal strings, placed in constant memory by the compiler; it has all its high bits at 1, so
   it is tested before any masking. Otherwise the low 48 bits are the count, and the bits above
   hold the state of the cycle detector (§15.2, A.2). */
typedef struct {
    int64_t counter;
    const MfoxClass *cls;
} MfoxHeader;

/* str: length in bytes (offset 16), then the bytes (offset 24), which may hold NUL bytes (A.2). A 0
   follows them, not counted in len: a str is passed to C as a cstr without a copy (§14). */
typedef struct {
    MfoxHeader header;
    int64_t len;
    char bytes[];
} MfoxStr;

/* StrBuilder (§4.2): length (offset 16, like a str), capacity, bytes (not followed by a 0). */
typedef struct {
    MfoxHeader header;
    int64_t len;
    int64_t cap;
    char *bytes;
} MfoxStrBuilder;

/* T[]: length (offset 16), capacity (24), cells (32), size of a cell (40), references in a cell (48). */
typedef struct {
    MfoxHeader header;
    int64_t len;
    int64_t cap;
    char *cells;
    int64_t cell_size;
    MfoxRefs *refs;
} MfoxArray;

/* {K: V} (§4.5): an insertion-ordered hash table. The keys are passed as an int64_t (a str: its
   address, compared by contents). Entries are kept in insertion order (keys() follows it); `index`
   holds, for each hash slot, 1 + the number of an entry (0: empty slot). A removed entry stays in
   place (used = 0) until the next growth, which compacts the entries. */
enum { MFOX_KEY_INT, MFOX_KEY_STR, MFOX_KEY_CHAR, MFOX_KEY_BOOL, MFOX_KEY_BYTE, MFOX_KEY_CUSTOM };

/* Keys compared by value through functions produced by the compiler (§4.5, §9.8): an object whose
   class implements Hashable (__hash__, __eq__), or a tuple, boxed into an object of boxed_size
   bytes after its header (refs: the references in the tuple). Such keys are counted references. */
typedef struct {
    int64_t (*hash)(int64_t key);
    bool (*equal)(int64_t a, int64_t b);
    int64_t boxed_size;   /* 0: the key is the object itself */
    MfoxRefs *refs;
} MfoxKeyOps;

typedef struct {
    MfoxHeader header;
    int64_t len;          /* offset 16: number of keys */
    int64_t count;        /* entries used, removed ones included */
    int64_t cap;          /* entries allocated */
    char *entries;        /* cap entries of entry_size bytes: {int64_t key; int64_t used; value} */
    int64_t entry_size;
    int64_t value_size;
    int64_t *index;       /* 2 * cap slots */
    int32_t key_kind;     /* MFOX_KEY_… */
    const char *probing;  /* "__eq__" or "__hash__" while it runs for a key (MFOX_KEY_CUSTOM): d must not change */
    MfoxRefs *value_refs; /* the counted references in a value, released with the dictionary */
    const MfoxKeyOps *key_ops; /* MFOX_KEY_CUSTOM */
} MfoxDict;

extern const MfoxClass mfox_class_str, mfox_class_array, mfox_class_array_refs, mfox_class_dict, mfox_class_builder;

/* ---------- Panics (§11.4, A.6): exit code 101 ---------- */
_Noreturn void mfox_panic(const char *file, int64_t line, int64_t column, const char *message);
_Noreturn void mfox_panic_loop(const char *file, int64_t line, int64_t column, bool dict);
_Noreturn void mfox_panic_index(const char *file, int64_t line, int64_t column, int64_t index_expr, int64_t size);
_Noreturn void mfox_panic_float_to_int(const char *file, int64_t line, int64_t column, const char *name, double x);
_Noreturn void mfox_panic_clamp_int(const char *file, int64_t line, int64_t column, int64_t low, int64_t high);
_Noreturn void mfox_panic_clamp_float(const char *file, int64_t line, int64_t column, double low, double high);

/* ---------- Memory (§15) ---------- */
void *mfox_alloc(int64_t size, const MfoxClass *cls); /* zero-filled, counter at 1 */
void mfox_retain(void *object);                              /* NULL and immortals: nothing */
void mfox_release(void *object);
int64_t mfox_live_objects(void); /* for the tests: objects allocated and not yet freed */
/* Cycle detector (§15.2): a pass now; for the tests, the threshold of the candidate list and
   the number of passes so far. */
void mfox_collect(void);
int64_t mfox_collect_threshold(void);
int64_t mfox_collect_passes(void);

/* x is C: the class of the object is C or one of its subclasses (§7.4). */
/* Is the object (or NULL: false) of this class or of a subclass? (§7.4) */
bool mfox_is_instance(const void *object, const MfoxClass *cls);
/* The itable of interface `id` for the class of object (§9.8), or NULL (object NULL, or its class
   does not implement it). */
void *const *mfox_find_itable(const void *object, const void *id);

/* Errors (§11): an Error object has its message (str) as first field. */
_Noreturn void mfox_panic_ignored_error(const char *file, int64_t line, int64_t column, const void *error);
_Noreturn void mfox_panic_caught_error(const char *file, int64_t line, int64_t column, const void *error);
void mfox_returning_error(const char *file, int64_t line, int64_t column, const void *error);
/* mfox test (§16.5) */
void mfox_test_begin(void);
void mfox_test_site(const char *file, int64_t line, int64_t column);
bool mfox_test_start(const char *name, const char *file, int64_t line, int64_t column);
_Noreturn void mfox_test_end(const void *error);
int32_t mfox_test_finish(void);
int64_t mfox_test_run(const char *exe, const char *file, const char *report, const char *mode);
void mfox_test_timeout(const char *seconds);
int32_t mfox_test_interrupted(void);
_Noreturn void mfox_test_stop(int32_t sig);
void mfox_main_error(const void *error); /* main -> T!: prints the unhandled error */

/* ---------- str ---------- */
MfoxStr *mfox_str_concat(const MfoxStr *a, const MfoxStr *b);
bool mfox_str_equal(const MfoxStr *a, const MfoxStr *b);
/* Byte-by-byte lexicographic order (like memcmp), the shortest first: < 0, 0 or > 0 (§7.3). */
int32_t mfox_str_compare(const MfoxStr *a, const MfoxStr *b);
MfoxStr *mfox_str_int(int64_t n);
MfoxStr *mfox_str_float(double d);
MfoxStr *mfox_str_f32(float f);
double mfox_f32_shown(float f);
MfoxStr *mfox_str_bool(bool b);
MfoxStr *mfox_str_char(int32_t c);
MfoxStr *mfox_str_from_cstr(const char *s); /* copy (NULL is checked before the call) */
MfoxStr *mfox_str_from_cstr_or_null(const char *s); /* cstr?: NULL gives null */

/* Operations of §4.2. A str keeps a 0 after its bytes (not counted in len), so that it can be
   passed to C as a cstr without a copy; it may also hold NUL bytes (A.2). */
MfoxStr *mfox_str_slice(MfoxStr *s, int64_t a, int64_t b, int64_t open, const char *file, int64_t line, int64_t column);
int64_t mfox_str_find(const MfoxStr *s, const MfoxStr *sub); /* -1: absent */
bool mfox_str_starts_with(const MfoxStr *s, const MfoxStr *p);
bool mfox_str_ends_with(const MfoxStr *s, const MfoxStr *p);
MfoxArray *mfox_str_split(const MfoxStr *s, const MfoxStr *sep, const char *file, int64_t line, int64_t column);
MfoxStr *mfox_str_join(const MfoxStr *sep, const MfoxArray *parts);
bool mfox_str_contains(const MfoxStr *s, const MfoxStr *sub);
MfoxStr *mfox_str_trim(MfoxStr *s);
MfoxStr *mfox_str_replace(MfoxStr *s, const MfoxStr *old, const MfoxStr *new_text, const char *file, int64_t line,
                          int64_t column);
MfoxArray *mfox_str_lines(const MfoxStr *s);
MfoxStr *mfox_str_lower(MfoxStr *s);
MfoxStr *mfox_str_upper(MfoxStr *s);
MfoxArray *mfox_str_bytes(const MfoxStr *s);
MfoxArray *mfox_str_chars(const MfoxStr *s, const char *file, int64_t line, int64_t column);
int64_t mfox_str_char_count(const MfoxStr *s, const char *file, int64_t line, int64_t column);
int64_t mfox_str_char_at(const MfoxStr *s, int64_t i, int32_t *c, const char *file, int64_t line, int64_t column);
/* Conversions that can fail: NULL and the value in *out, or a new Error of class error_class. */
void *mfox_str_to_int(const MfoxStr *s, int64_t *out, const MfoxClass *error_class);
void *mfox_str_to_float(const MfoxStr *s, double *out, const MfoxClass *error_class);
void *mfox_str_from_bytes(const MfoxArray *t, MfoxStr **out, const MfoxClass *error_class);
MfoxStr *mfox_str_from_chars(const MfoxArray *t);

/* ---------- StrBuilder (§4.2): add writes the text of str(x) into the buffer ---------- */
MfoxStrBuilder *mfox_builder_new(int64_t capacity, const char *file, int64_t line, int64_t column);
void mfox_builder_add_str(MfoxStrBuilder *b, const MfoxStr *s);
void mfox_builder_add_builder(MfoxStrBuilder *b, const MfoxStrBuilder *o); /* o may be b */
void mfox_builder_add_int(MfoxStrBuilder *b, int64_t n);
void mfox_builder_add_float(MfoxStrBuilder *b, double d);
void mfox_builder_add_f32(MfoxStrBuilder *b, float f);
void mfox_builder_add_bool(MfoxStrBuilder *b, bool v);
void mfox_builder_add_char(MfoxStrBuilder *b, int32_t c);
void mfox_builder_clear(MfoxStrBuilder *b);
MfoxStr *mfox_builder_str(const MfoxStrBuilder *b); /* str(b): a copy */
/* f"…" (§7.7): a hidden buffer on the stack, become a str without a copy; the formats {x:…} */
void mfox_fstring_begin(MfoxStrBuilder *b, int64_t capacity);
MfoxStr *mfox_fstring_end(MfoxStrBuilder *b);
void mfox_builder_format_int(MfoxStrBuilder *b, int64_t n, int32_t align, bool plus, bool zero, int64_t width, int32_t type);
void mfox_builder_format_float(MfoxStrBuilder *b, double x, int32_t align, bool plus, bool zero, int64_t width,
                               int64_t precision, int32_t type);
void mfox_builder_format_str(MfoxStrBuilder *b, const MfoxStr *s, int32_t align, int64_t width);
/* str(t) of a container (§4.6): "…" and '…' as in the code, escaped */
void mfox_builder_add_quoted(MfoxStrBuilder *b, const char *p, int64_t n);
void mfox_builder_add_quoted_char(MfoxStrBuilder *b, int32_t c);

/* ---------- Arguments and input/output (C part of the io module, lib/io.mfox) ---------- */
void mfox_set_args(int32_t argc, char **argv); /* called by main before anything */
int64_t mfox_io_arg_count(void);
const char *mfox_io_arg(int64_t i);
void *mfox_io_stream(int32_t n);                    /* 0: stdin, 1: stdout, 2: stderr */
void mfox_io_put_line(void *stream, const char *bytes, int64_t n); /* bytes then '\n', in one piece */
int64_t mfox_io_problem(void);                     /* the kind of the last error: a FileProblem (§11.6) */
const char *mfox_io_error(const char *path);   /* "path: reason" of the last error */
/* The text read is handed over in parts, between its NUL bytes (a cstr stops at the first one). */
int64_t mfox_io_read_all(void *stream);            /* number of parts, -1: error */
int64_t mfox_io_read_line(void *stream);           /* number of parts, -1: end of stream */
const char *mfox_io_part(int64_t i);
/* The text read is checked (§4.2): its first invalid UTF-8 byte, in its line (-1: valid), and
   that line counted from 0 in the text. */
int64_t mfox_io_bad_byte(void);
int64_t mfox_io_bad_line(void);
int64_t mfox_io_stdin_lines(void);                 /* lines read so far from standard input */
bool mfox_cstr_valid(const char *s);               /* the text an extern '-> cstr' returned is valid UTF-8 (§4.2) */
/* Open files, io.Reader and io.Writer (§13.3): the C part, held by the object. */
void *mfox_file_open(const char *path, int32_t mode, const char *file, int64_t line, int64_t column);
const char *mfox_file_at_file(void *file);
int64_t mfox_file_at_line(void *file);
int64_t mfox_file_at_column(void *file);
void *mfox_file_standard(int32_t n);
int32_t mfox_file_closed(void *file);
const char *mfox_file_path(void *file);
int64_t mfox_file_read_line(void *file);  /* parts, -1: end, -2: read error */
int64_t mfox_file_read_all(void *file);   /* parts, -1: read error */
int64_t mfox_file_read_bytes(void *file, int64_t max); /* parts, -1: end, -2: read error */
int64_t mfox_file_lines(void *file);      /* lines read so far */
void mfox_file_put(void *file, const char *bytes, int64_t n);
void mfox_file_put_byte(void *file, uint8_t b);
int32_t mfox_file_flush(void *file);      /* 0, -1: the first write error */
int32_t mfox_file_close(void *file);      /* 0, -1: the first write or close error */
void mfox_file_drop(void *file);          /* the object is freed: implicit close, panics if it fails */

/* ---------- T[] ---------- */
MfoxArray *mfox_array_new(int64_t cell_size, int32_t counted_cells, int64_t capacity);
void mfox_fixed_view(MfoxArray *view, void *cells, int64_t n, int64_t cell_size, int32_t counted_cells, MfoxRefs *refs);
void mfox_array_fill(MfoxArray *t, const void *cells, int64_t n);
int32_t mfox_c_abi_sysv(void);
MfoxArray *mfox_array_new_refs(int64_t cell_size, MfoxRefs *refs, int64_t capacity);
/* The same, for cells that can never lead back to the array (§15.2): never a candidate. */
MfoxArray *mfox_array_new_acyclic(int64_t cell_size, MfoxRefs *refs, int64_t capacity);
typedef bool (*MfoxLess)(void *f, const void *a, const void *b);
void mfox_array_sort(MfoxArray *t, MfoxLess less, void *f, const char *file, int64_t line, int64_t column);
void mfox_array_reserve(MfoxArray *t, int64_t n);
MfoxArray *mfox_array_concat(const MfoxArray *t, const MfoxArray *u);
void mfox_array_extend(MfoxArray *t, const MfoxArray *u);
typedef bool (*MfoxEqual)(const void *cell, const void *x);
int64_t mfox_array_find(const MfoxArray *t, const void *x, MfoxEqual equal); /* -1: absent */
void mfox_array_reverse(MfoxArray *t);
MfoxArray *mfox_array_slice(const MfoxArray *t, int64_t a, int64_t b, int64_t open, const char *file, int64_t line, int64_t column);
void *mfox_array_push(MfoxArray *t); /* appends a zero-filled cell, returns its address */
/* The methods of §4.2 (the cells left free are zero-filled again). insert returns the new cell. */
void *mfox_array_insert(MfoxArray *t, int64_t i, const char *file, int64_t line, int64_t column);
void mfox_array_pop(MfoxArray *t, void *out, const char *file, int64_t line, int64_t column);
void mfox_array_remove(MfoxArray *t, int64_t i, void *out, const char *file, int64_t line, int64_t column);
void mfox_array_clear(MfoxArray *t);

/* ---------- Repetition (§7.2): x * n, a new value; n < 0 panics at file:line:column ---------- */
MfoxStr *mfox_str_repeat(const MfoxStr *s, int64_t n, const char *file, int64_t line, int64_t column);
MfoxArray *mfox_array_repeat(const MfoxArray *t, int64_t n, const char *file, int64_t line, int64_t column);

/* ---------- {K: V} ---------- */
MfoxDict *mfox_dict_new(int64_t value_size, int32_t key_kind, int32_t counted_values);
MfoxDict *mfox_dict_new_refs(int64_t value_size, int32_t key_kind, MfoxRefs *value_refs);
MfoxDict *mfox_dict_new_acyclic(int64_t value_size, int32_t key_kind, MfoxRefs *value_refs);
MfoxDict *mfox_dict_new_keyed(int64_t value_size, const MfoxKeyOps *ops, MfoxRefs *value_refs, int32_t acyclic);
int64_t mfox_str_hash(const MfoxStr *s); /* the hash of the contents of a str (SipHash-1-3, keyed for the process) */
int64_t mfox_hash_combine(int64_t h, int64_t x); /* the hash of a tuple: that of its first fields, then of the next */
void *mfox_dict_find(MfoxDict *d, int64_t key); /* the value cell, or NULL */
/* d[k]: the value cell; an absent key panics at file:line:column. */
void *mfox_dict_get(MfoxDict *d, int64_t key, const char *file, int64_t line, int64_t column);
void *mfox_dict_slot(MfoxDict *d, int64_t key, const char *file, int64_t line, int64_t column); /* the value cell, added (filled with zeros) if absent */
bool mfox_dict_remove(MfoxDict *d, int64_t key, const char *file, int64_t line, int64_t column);  /* true if the key was there; an absent key: false */
MfoxArray *mfox_dict_keys(MfoxDict *d);         /* the keys, in insertion order */
void mfox_dict_clear(MfoxDict *d, const char *file, int64_t line, int64_t column); /* d.clear() */
int64_t mfox_dict_next(MfoxDict *d, int64_t i);     /* for-in: the next entry in use (-1: none)     */
int64_t mfox_dict_key_at(MfoxDict *d, int64_t i);   /* for-in: its key, widened to an i64 */
void *mfox_dict_value_at(MfoxDict *d, int64_t i);   /* for-in: the address of its value */

/* ---------- The C part of the os module (lib/os.mfox) ---------- */
bool mfox_os_exists(const char *path);
bool mfox_os_is_dir(const char *path);
bool mfox_os_is_file(const char *path);
const char *mfox_os_make_temp_dir(const char *dir); /* NULL: impossible (see mfox_io_error) */
int32_t mfox_os_make_dir(const char *path);         /* 0, -1: error (see mfox_io_error) */
int64_t mfox_os_list_dir(const char *path);         /* number of names, -1: error */
const char *mfox_os_dir_name(int64_t i);            /* the names of the last mfox_os_list_dir, sorted */
const char *mfox_os_realpath(const char *path); /* NULL: impossible */
void *mfox_os_command_new(void);
void mfox_os_command_arg(void *command, const char *arg);
int64_t mfox_os_command_run_as(void *command, const char *program); /* exit code (128 + n: signal n), -1: not started */

double mfox_time_now(void);                         /* seconds since 1970-01-01 (UTC) */
double mfox_time_elapsed(void);                     /* seconds since the start of the program (monotonic) */
void mfox_time_sleep(double seconds);               /* seconds > 0, possibly INF; not NaN */

void mfox_random_seed(int64_t n);                   /* the same n gives the same draws */
int64_t mfox_random_int_between(int64_t a, int64_t b); /* a <= b, both included */
double mfox_random_float(void);                     /* in [0, 1), 53 random bits */

#endif
