// libgit2 bindings using dlopen/dlsym
// No compile-time dependency on libgit2 headers

#include <dlfcn.h>
#include <moonbit.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

// ===== Type definitions (opaque pointers) =====

typedef struct git_repository git_repository;
typedef struct git_reference git_reference;
typedef struct git_revwalk git_revwalk;
typedef struct git_commit git_commit;
// git_signature struct definition (matches libgit2's actual layout)
typedef struct {
    int64_t time;
    int offset;
    char sign;
} git_time;

typedef struct {
    char *name;
    char *email;
    git_time when;
} git_signature;
// git_error struct definition
typedef struct {
    char *message;
    int klass;
} git_error;

// git_oid is a 20-byte hash
#define GIT_OID_RAWSZ 20
#define GIT_OID_HEXSZ (GIT_OID_RAWSZ * 2)

typedef struct {
    unsigned char id[GIT_OID_RAWSZ];
} git_oid;

// ===== Function pointer declarations =====

#define LIBGIT2_FUNCTIONS \
    IMPORT_FUNC(int, git_libgit2_init, (void)) \
    IMPORT_FUNC(int, git_libgit2_shutdown, (void)) \
    IMPORT_FUNC(int, git_repository_open, (git_repository **out, const char *path)) \
    IMPORT_FUNC(void, git_repository_free, (git_repository *repo)) \
    IMPORT_FUNC(const char*, git_repository_path, (const git_repository *repo)) \
    IMPORT_FUNC(int, git_repository_head, (git_reference **out, git_repository *repo)) \
    IMPORT_FUNC(void, git_reference_free, (git_reference *ref)) \
    IMPORT_FUNC(const char*, git_reference_name, (const git_reference *ref)) \
    IMPORT_FUNC(const git_oid*, git_reference_target, (const git_reference *ref)) \
    IMPORT_FUNC(int, git_revwalk_new, (git_revwalk **out, git_repository *repo)) \
    IMPORT_FUNC(void, git_revwalk_free, (git_revwalk *walk)) \
    IMPORT_FUNC(int, git_revwalk_sorting, (git_revwalk *walk, unsigned int sort_mode)) \
    IMPORT_FUNC(int, git_revwalk_push_head, (git_revwalk *walk)) \
    IMPORT_FUNC(int, git_revwalk_next, (git_oid *out, git_revwalk *walk)) \
    IMPORT_FUNC(int, git_commit_lookup, (git_commit **commit, git_repository *repo, const git_oid *id)) \
    IMPORT_FUNC(void, git_commit_free, (git_commit *commit)) \
    IMPORT_FUNC(const git_oid*, git_commit_id, (const git_commit *commit)) \
    IMPORT_FUNC(const char*, git_commit_message, (const git_commit *commit)) \
    IMPORT_FUNC(const char*, git_commit_summary, (git_commit *commit)) \
    IMPORT_FUNC(int64_t, git_commit_time, (const git_commit *commit)) \
    IMPORT_FUNC(const git_signature*, git_commit_author, (const git_commit *commit)) \
    IMPORT_FUNC(const git_signature*, git_commit_committer, (const git_commit *commit)) \
    IMPORT_FUNC(int, git_oid_tostr, (char *out, size_t n, const git_oid *id)) \
    IMPORT_FUNC(const git_error*, git_error_last, (void))

// Declare function pointers
#define IMPORT_FUNC(ret, name, params) static ret (*name##_ptr) params = NULL;
LIBGIT2_FUNCTIONS
#undef IMPORT_FUNC

// Library handle
static void *libgit2_handle = NULL;

// ===== Library loading =====

int32_t git2_load_library(void) {
    if (libgit2_handle != NULL) {
        return 0; // Already loaded
    }

    // Try different library names/paths
#ifdef __MACH__
    // macOS
    libgit2_handle = dlopen("libgit2.dylib", RTLD_LAZY);
    if (!libgit2_handle) libgit2_handle = dlopen("/usr/local/lib/libgit2.dylib", RTLD_LAZY);
    if (!libgit2_handle) libgit2_handle = dlopen("/opt/homebrew/lib/libgit2.dylib", RTLD_LAZY);
    // Try homebrew cellar path
    if (!libgit2_handle) {
        // Common homebrew paths
        const char *paths[] = {
            "/Users/mizchi/brew/lib/libgit2.dylib",
            "/usr/local/Cellar/libgit2/1.9.1/lib/libgit2.dylib",
            "/opt/homebrew/Cellar/libgit2/1.9.1/lib/libgit2.dylib",
            NULL
        };
        for (int i = 0; paths[i] != NULL; i++) {
            libgit2_handle = dlopen(paths[i], RTLD_LAZY);
            if (libgit2_handle) break;
        }
    }
#else
    // Linux
    libgit2_handle = dlopen("libgit2.so.1.9", RTLD_LAZY);
    if (!libgit2_handle) libgit2_handle = dlopen("libgit2.so.1", RTLD_LAZY);
    if (!libgit2_handle) libgit2_handle = dlopen("libgit2.so", RTLD_LAZY);
#endif

    if (!libgit2_handle) {
        return 1; // Failed to load library
    }

    // Load all function pointers
#define IMPORT_FUNC(ret, name, params) \
    name##_ptr = dlsym(libgit2_handle, #name); \
    if (!name##_ptr) { \
        dlclose(libgit2_handle); \
        libgit2_handle = NULL; \
        return 2; \
    }
    LIBGIT2_FUNCTIONS
#undef IMPORT_FUNC

    return 0;
}

// ===== Helper functions =====

static char* bytes_to_cstring(moonbit_bytes_t bytes) {
    int32_t len = Moonbit_array_length(bytes);
    char* str = (char*)malloc(len + 1);
    memcpy(str, bytes, len);
    str[len] = '\0';
    return str;
}

static moonbit_bytes_t cstring_to_bytes(const char* str) {
    if (str == NULL) {
        return moonbit_make_bytes(0, 0);
    }
    int len = strlen(str);
    moonbit_bytes_t result = moonbit_make_bytes(len, 0);
    memcpy(result, str, len);
    return result;
}

// ===== Exported wrapper functions =====

int32_t git2_init(void) {
    if (libgit2_handle == NULL) {
        int32_t err = git2_load_library();
        if (err != 0) return -err;
    }
    return git_libgit2_init_ptr();
}

int32_t git2_shutdown(void) {
    if (git_libgit2_shutdown_ptr == NULL) return -1;
    return git_libgit2_shutdown_ptr();
}

git_repository* git2_repository_open(moonbit_bytes_t path) {
    if (git_repository_open_ptr == NULL) return NULL;
    char* path_str = bytes_to_cstring(path);
    git_repository* repo = NULL;
    int err = git_repository_open_ptr(&repo, path_str);
    free(path_str);
    if (err != 0) {
        return NULL;
    }
    return repo;
}

void git2_repository_free(git_repository* repo) {
    if (git_repository_free_ptr != NULL && repo != NULL) {
        git_repository_free_ptr(repo);
    }
}

int32_t git2_repository_is_null(git_repository* repo) {
    return repo == NULL ? 1 : 0;
}

moonbit_bytes_t git2_repository_path(git_repository* repo) {
    if (git_repository_path_ptr == NULL) return moonbit_make_bytes(0, 0);
    const char* path = git_repository_path_ptr(repo);
    return cstring_to_bytes(path);
}

git_reference* git2_repository_head(git_repository* repo) {
    if (git_repository_head_ptr == NULL) return NULL;
    git_reference* ref = NULL;
    int err = git_repository_head_ptr(&ref, repo);
    if (err != 0) {
        return NULL;
    }
    return ref;
}

void git2_reference_free(git_reference* ref) {
    if (git_reference_free_ptr != NULL && ref != NULL) {
        git_reference_free_ptr(ref);
    }
}

int32_t git2_reference_is_null(git_reference* ref) {
    return ref == NULL ? 1 : 0;
}

moonbit_bytes_t git2_reference_name(git_reference* ref) {
    if (git_reference_name_ptr == NULL) return moonbit_make_bytes(0, 0);
    const char* name = git_reference_name_ptr(ref);
    return cstring_to_bytes(name);
}

moonbit_bytes_t git2_reference_target_str(git_reference* ref) {
    if (git_reference_target_ptr == NULL || git_oid_tostr_ptr == NULL) {
        return moonbit_make_bytes(0, 0);
    }
    const git_oid* oid = git_reference_target_ptr(ref);
    if (oid == NULL) {
        return moonbit_make_bytes(0, 0);
    }
    char buf[GIT_OID_HEXSZ + 1];
    git_oid_tostr_ptr(buf, sizeof(buf), oid);
    return cstring_to_bytes(buf);
}

// ===== Revwalk =====

git_revwalk* git2_revwalk_new(git_repository* repo) {
    if (git_revwalk_new_ptr == NULL) return NULL;
    git_revwalk* walk = NULL;
    int err = git_revwalk_new_ptr(&walk, repo);
    if (err != 0) {
        return NULL;
    }
    return walk;
}

void git2_revwalk_free(git_revwalk* walk) {
    if (git_revwalk_free_ptr != NULL && walk != NULL) {
        git_revwalk_free_ptr(walk);
    }
}

int32_t git2_revwalk_is_null(git_revwalk* walk) {
    return walk == NULL ? 1 : 0;
}

int32_t git2_revwalk_push_head(git_revwalk* walk) {
    if (git_revwalk_push_head_ptr == NULL) return -1;
    return git_revwalk_push_head_ptr(walk);
}

int32_t git2_revwalk_sorting(git_revwalk* walk, int32_t sort_mode) {
    if (git_revwalk_sorting_ptr == NULL) return -1;
    return git_revwalk_sorting_ptr(walk, sort_mode);
}

// OID holder
typedef struct {
    git_oid oid;
    int valid;
} oid_holder_t;

oid_holder_t* git2_oid_holder_new(void) {
    oid_holder_t* holder = (oid_holder_t*)malloc(sizeof(oid_holder_t));
    holder->valid = 0;
    return holder;
}

void git2_oid_holder_free(oid_holder_t* holder) {
    if (holder != NULL) {
        free(holder);
    }
}

int32_t git2_revwalk_next(git_revwalk* walk, oid_holder_t* holder) {
    if (git_revwalk_next_ptr == NULL) return -1;
    int err = git_revwalk_next_ptr(&holder->oid, walk);
    holder->valid = (err == 0) ? 1 : 0;
    return err;
}

// ===== Commit =====

git_commit* git2_commit_lookup(git_repository* repo, oid_holder_t* holder) {
    if (git_commit_lookup_ptr == NULL || !holder->valid) {
        return NULL;
    }
    git_commit* commit = NULL;
    int err = git_commit_lookup_ptr(&commit, repo, &holder->oid);
    if (err != 0) {
        return NULL;
    }
    return commit;
}

void git2_commit_free(git_commit* commit) {
    if (git_commit_free_ptr != NULL && commit != NULL) {
        git_commit_free_ptr(commit);
    }
}

int32_t git2_commit_is_null(git_commit* commit) {
    return commit == NULL ? 1 : 0;
}

moonbit_bytes_t git2_commit_message(git_commit* commit) {
    if (git_commit_message_ptr == NULL) return moonbit_make_bytes(0, 0);
    const char* msg = git_commit_message_ptr(commit);
    return cstring_to_bytes(msg);
}

moonbit_bytes_t git2_commit_summary(git_commit* commit) {
    if (git_commit_summary_ptr == NULL) return moonbit_make_bytes(0, 0);
    const char* summary = git_commit_summary_ptr(commit);
    return cstring_to_bytes(summary);
}

moonbit_bytes_t git2_commit_id_str(git_commit* commit) {
    if (git_commit_id_ptr == NULL || git_oid_tostr_ptr == NULL) {
        return moonbit_make_bytes(0, 0);
    }
    const git_oid* oid = git_commit_id_ptr(commit);
    char buf[GIT_OID_HEXSZ + 1];
    git_oid_tostr_ptr(buf, sizeof(buf), oid);
    return cstring_to_bytes(buf);
}

int64_t git2_commit_time(git_commit* commit) {
    if (git_commit_time_ptr == NULL) return 0;
    return git_commit_time_ptr(commit);
}

moonbit_bytes_t git2_commit_author_name(git_commit* commit) {
    if (git_commit_author_ptr == NULL) return moonbit_make_bytes(0, 0);
    const git_signature* sig = git_commit_author_ptr(commit);
    if (sig == NULL) {
        return moonbit_make_bytes(0, 0);
    }
    return cstring_to_bytes(sig->name);
}

moonbit_bytes_t git2_commit_author_email(git_commit* commit) {
    if (git_commit_author_ptr == NULL) return moonbit_make_bytes(0, 0);
    const git_signature* sig = git_commit_author_ptr(commit);
    if (sig == NULL) {
        return moonbit_make_bytes(0, 0);
    }
    return cstring_to_bytes(sig->email);
}

moonbit_bytes_t git2_commit_committer_name(git_commit* commit) {
    if (git_commit_committer_ptr == NULL) return moonbit_make_bytes(0, 0);
    const git_signature* sig = git_commit_committer_ptr(commit);
    if (sig == NULL) {
        return moonbit_make_bytes(0, 0);
    }
    return cstring_to_bytes(sig->name);
}

moonbit_bytes_t git2_commit_committer_email(git_commit* commit) {
    if (git_commit_committer_ptr == NULL) return moonbit_make_bytes(0, 0);
    const git_signature* sig = git_commit_committer_ptr(commit);
    if (sig == NULL) {
        return moonbit_make_bytes(0, 0);
    }
    return cstring_to_bytes(sig->email);
}

// ===== Error =====

moonbit_bytes_t git2_error_last_message(void) {
    if (git_error_last_ptr == NULL) {
        return cstring_to_bytes("libgit2 not loaded");
    }
    const git_error* err = git_error_last_ptr();
    if (err == NULL) {
        return cstring_to_bytes("Unknown error");
    }
    return cstring_to_bytes(err->message);
}

// ===== Library status =====

int32_t git2_is_loaded(void) {
    return libgit2_handle != NULL ? 1 : 0;
}

// ===== Status =====

// git_status_t flags (from libgit2)
#define GIT_STATUS_CURRENT          0
#define GIT_STATUS_INDEX_NEW        (1u << 0)
#define GIT_STATUS_INDEX_MODIFIED   (1u << 1)
#define GIT_STATUS_INDEX_DELETED    (1u << 2)
#define GIT_STATUS_INDEX_RENAMED    (1u << 3)
#define GIT_STATUS_INDEX_TYPECHANGE (1u << 4)
#define GIT_STATUS_WT_NEW           (1u << 7)
#define GIT_STATUS_WT_MODIFIED      (1u << 8)
#define GIT_STATUS_WT_DELETED       (1u << 9)
#define GIT_STATUS_WT_TYPECHANGE    (1u << 10)
#define GIT_STATUS_WT_RENAMED       (1u << 11)
#define GIT_STATUS_WT_UNREADABLE    (1u << 12)
#define GIT_STATUS_IGNORED          (1u << 14)
#define GIT_STATUS_CONFLICTED       (1u << 15)

typedef struct git_status_list git_status_list;
typedef struct git_status_options git_status_options;

typedef struct {
    unsigned int flags;
    const char *old_path;
    const char *new_path;
} git_status_entry_simple;

// Additional function pointers for status
static int (*git_status_list_new_ptr)(git_status_list **out, git_repository *repo, const git_status_options *opts) = NULL;
static void (*git_status_list_free_ptr)(git_status_list *list) = NULL;
static size_t (*git_status_list_entrycount_ptr)(const git_status_list *list) = NULL;
static const void* (*git_status_byindex_ptr)(git_status_list *list, size_t idx) = NULL;
static int (*git_status_options_init_ptr)(git_status_options *opts, unsigned int version) = NULL;

// Load status functions
int32_t git2_load_status_functions(void) {
    if (libgit2_handle == NULL) return -1;

    git_status_list_new_ptr = dlsym(libgit2_handle, "git_status_list_new");
    git_status_list_free_ptr = dlsym(libgit2_handle, "git_status_list_free");
    git_status_list_entrycount_ptr = dlsym(libgit2_handle, "git_status_list_entrycount");
    git_status_byindex_ptr = dlsym(libgit2_handle, "git_status_byindex");
    git_status_options_init_ptr = dlsym(libgit2_handle, "git_status_options_init");

    return (git_status_list_new_ptr && git_status_list_free_ptr &&
            git_status_list_entrycount_ptr && git_status_byindex_ptr) ? 0 : -1;
}

// Status entry holder for iteration
typedef struct {
    git_status_list *list;
    size_t count;
    size_t current;
} status_iterator_t;

status_iterator_t* git2_status_new(git_repository* repo) {
    if (git_status_list_new_ptr == NULL) {
        git2_load_status_functions();
    }
    if (git_status_list_new_ptr == NULL) return NULL;

    git_status_list *list = NULL;
    int err = git_status_list_new_ptr(&list, repo, NULL);
    if (err != 0) {
        return NULL;
    }

    status_iterator_t *iter = (status_iterator_t*)malloc(sizeof(status_iterator_t));
    iter->list = list;
    iter->count = git_status_list_entrycount_ptr(list);
    iter->current = 0;
    return iter;
}

void git2_status_free(status_iterator_t* iter) {
    if (iter != NULL) {
        if (iter->list != NULL && git_status_list_free_ptr != NULL) {
            git_status_list_free_ptr(iter->list);
        }
        free(iter);
    }
}

int32_t git2_status_is_null(status_iterator_t* iter) {
    return iter == NULL ? 1 : 0;
}

int32_t git2_status_count(status_iterator_t* iter) {
    if (iter == NULL) return 0;
    return (int32_t)iter->count;
}

// Returns 0 if entry available, -1 if done
int32_t git2_status_next(status_iterator_t* iter) {
    if (iter == NULL || iter->current >= iter->count) {
        return -1;
    }
    return 0;
}

void git2_status_advance(status_iterator_t* iter) {
    if (iter != NULL) {
        iter->current++;
    }
}

// Get current entry's status flags
int32_t git2_status_entry_flags(status_iterator_t* iter) {
    if (iter == NULL || iter->current >= iter->count) return 0;
    if (git_status_byindex_ptr == NULL) return 0;

    // git_status_entry structure: first field is status flags (unsigned int)
    const uint32_t *entry = (const uint32_t*)git_status_byindex_ptr(iter->list, iter->current);
    if (entry == NULL) return 0;
    return (int32_t)*entry;
}

// Get current entry's path
moonbit_bytes_t git2_status_entry_path(status_iterator_t* iter) {
    if (iter == NULL || iter->current >= iter->count) {
        return moonbit_make_bytes(0, 0);
    }
    if (git_status_byindex_ptr == NULL) {
        return moonbit_make_bytes(0, 0);
    }

    // git_status_entry: { status, head_to_index, index_to_workdir }
    // We need to access the diff_delta which has the path
    // For simplicity, get the new_file path from index_to_workdir or head_to_index
    const void *entry = git_status_byindex_ptr(iter->list, iter->current);
    if (entry == NULL) {
        return moonbit_make_bytes(0, 0);
    }

    // The entry structure is:
    // struct git_status_entry {
    //     git_status_t status;
    //     git_diff_delta *head_to_index;
    //     git_diff_delta *index_to_workdir;
    // };
    // And git_diff_delta has old_file and new_file with paths

    // Skip status (4 bytes) + pointer alignment
    const void **ptrs = (const void**)((const char*)entry + sizeof(uint32_t) + 4);

    // Try index_to_workdir first (for working tree changes)
    const void *delta = ptrs[1]; // index_to_workdir
    if (delta == NULL) {
        delta = ptrs[0]; // head_to_index
    }
    if (delta == NULL) {
        return moonbit_make_bytes(0, 0);
    }

    // git_diff_delta first has old_file then new_file
    // git_diff_file has: oid, path, size, flags, mode
    // path is at offset after oid (20 bytes for SHA1)
    // Actually the structure is more complex, let's use a simpler approach

    // For now, return empty - we'll fix this with a simpler API
    return moonbit_make_bytes(0, 0);
}

// ===== Branches =====

typedef struct git_branch_iterator git_branch_iterator;

static int (*git_branch_iterator_new_ptr)(git_branch_iterator **out, git_repository *repo, int list_flags) = NULL;
static int (*git_branch_next_ptr)(git_reference **out, int *out_type, git_branch_iterator *iter) = NULL;
static void (*git_branch_iterator_free_ptr)(git_branch_iterator *iter) = NULL;

int32_t git2_load_branch_functions(void) {
    if (libgit2_handle == NULL) return -1;

    git_branch_iterator_new_ptr = dlsym(libgit2_handle, "git_branch_iterator_new");
    git_branch_next_ptr = dlsym(libgit2_handle, "git_branch_next");
    git_branch_iterator_free_ptr = dlsym(libgit2_handle, "git_branch_iterator_free");

    return (git_branch_iterator_new_ptr && git_branch_next_ptr && git_branch_iterator_free_ptr) ? 0 : -1;
}

#define GIT_BRANCH_LOCAL  1
#define GIT_BRANCH_REMOTE 2
#define GIT_BRANCH_ALL    (GIT_BRANCH_LOCAL | GIT_BRANCH_REMOTE)

typedef struct {
    git_branch_iterator *iter;
    git_reference *current_ref;
    int current_type;
} branch_iterator_t;

branch_iterator_t* git2_branch_iterator_new(git_repository* repo, int32_t flags) {
    if (git_branch_iterator_new_ptr == NULL) {
        git2_load_branch_functions();
    }
    if (git_branch_iterator_new_ptr == NULL) return NULL;

    git_branch_iterator *iter = NULL;
    int err = git_branch_iterator_new_ptr(&iter, repo, flags);
    if (err != 0) {
        return NULL;
    }

    branch_iterator_t *result = (branch_iterator_t*)malloc(sizeof(branch_iterator_t));
    result->iter = iter;
    result->current_ref = NULL;
    result->current_type = 0;
    return result;
}

void git2_branch_iterator_free(branch_iterator_t* iter) {
    if (iter != NULL) {
        if (iter->current_ref != NULL && git_reference_free_ptr != NULL) {
            git_reference_free_ptr(iter->current_ref);
        }
        if (iter->iter != NULL && git_branch_iterator_free_ptr != NULL) {
            git_branch_iterator_free_ptr(iter->iter);
        }
        free(iter);
    }
}

int32_t git2_branch_iterator_is_null(branch_iterator_t* iter) {
    return iter == NULL ? 1 : 0;
}

// Returns 0 if next branch available, -1 if done
int32_t git2_branch_next(branch_iterator_t* iter) {
    if (iter == NULL || git_branch_next_ptr == NULL) return -1;

    // Free previous reference
    if (iter->current_ref != NULL && git_reference_free_ptr != NULL) {
        git_reference_free_ptr(iter->current_ref);
        iter->current_ref = NULL;
    }

    int err = git_branch_next_ptr(&iter->current_ref, &iter->current_type, iter->iter);
    return err;
}

moonbit_bytes_t git2_branch_name(branch_iterator_t* iter) {
    if (iter == NULL || iter->current_ref == NULL) {
        return moonbit_make_bytes(0, 0);
    }
    if (git_reference_name_ptr == NULL) {
        return moonbit_make_bytes(0, 0);
    }
    const char *name = git_reference_name_ptr(iter->current_ref);
    // Strip refs/heads/ or refs/remotes/ prefix
    if (strncmp(name, "refs/heads/", 11) == 0) {
        name += 11;
    } else if (strncmp(name, "refs/remotes/", 13) == 0) {
        name += 13;
    }
    return cstring_to_bytes(name);
}

int32_t git2_branch_type(branch_iterator_t* iter) {
    if (iter == NULL) return 0;
    return iter->current_type;
}

// ===== Diff =====

typedef struct git_diff git_diff;
typedef struct git_diff_options git_diff_options;
typedef struct git_diff_stats git_diff_stats;

static int (*git_diff_index_to_workdir_ptr)(git_diff **diff, git_repository *repo, void *index, const git_diff_options *opts) = NULL;
static void (*git_diff_free_ptr)(git_diff *diff) = NULL;
static size_t (*git_diff_num_deltas_ptr)(const git_diff *diff) = NULL;
static const void* (*git_diff_get_delta_ptr)(const git_diff *diff, size_t idx) = NULL;
static int (*git_diff_get_stats_ptr)(git_diff_stats **out, git_diff *diff) = NULL;
static void (*git_diff_stats_free_ptr)(git_diff_stats *stats) = NULL;
static size_t (*git_diff_stats_files_changed_ptr)(const git_diff_stats *stats) = NULL;
static size_t (*git_diff_stats_insertions_ptr)(const git_diff_stats *stats) = NULL;
static size_t (*git_diff_stats_deletions_ptr)(const git_diff_stats *stats) = NULL;

int32_t git2_load_diff_functions(void) {
    if (libgit2_handle == NULL) return -1;

    git_diff_index_to_workdir_ptr = dlsym(libgit2_handle, "git_diff_index_to_workdir");
    git_diff_free_ptr = dlsym(libgit2_handle, "git_diff_free");
    git_diff_num_deltas_ptr = dlsym(libgit2_handle, "git_diff_num_deltas");
    git_diff_get_delta_ptr = dlsym(libgit2_handle, "git_diff_get_delta");
    git_diff_get_stats_ptr = dlsym(libgit2_handle, "git_diff_get_stats");
    git_diff_stats_free_ptr = dlsym(libgit2_handle, "git_diff_stats_free");
    git_diff_stats_files_changed_ptr = dlsym(libgit2_handle, "git_diff_stats_files_changed");
    git_diff_stats_insertions_ptr = dlsym(libgit2_handle, "git_diff_stats_insertions");
    git_diff_stats_deletions_ptr = dlsym(libgit2_handle, "git_diff_stats_deletions");

    return (git_diff_index_to_workdir_ptr && git_diff_free_ptr && git_diff_num_deltas_ptr) ? 0 : -1;
}

typedef struct {
    git_diff *diff;
    size_t num_deltas;
} diff_t;

diff_t* git2_diff_index_to_workdir(git_repository* repo) {
    if (git_diff_index_to_workdir_ptr == NULL) {
        git2_load_diff_functions();
    }
    if (git_diff_index_to_workdir_ptr == NULL) return NULL;

    git_diff *diff = NULL;
    int err = git_diff_index_to_workdir_ptr(&diff, repo, NULL, NULL);
    if (err != 0) {
        return NULL;
    }

    diff_t *result = (diff_t*)malloc(sizeof(diff_t));
    result->diff = diff;
    result->num_deltas = git_diff_num_deltas_ptr ? git_diff_num_deltas_ptr(diff) : 0;
    return result;
}

void git2_diff_free(diff_t* d) {
    if (d != NULL) {
        if (d->diff != NULL && git_diff_free_ptr != NULL) {
            git_diff_free_ptr(d->diff);
        }
        free(d);
    }
}

int32_t git2_diff_is_null(diff_t* d) {
    return d == NULL ? 1 : 0;
}

int32_t git2_diff_num_deltas(diff_t* d) {
    if (d == NULL) return 0;
    return (int32_t)d->num_deltas;
}

// Diff stats
typedef struct {
    size_t files_changed;
    size_t insertions;
    size_t deletions;
} diff_stats_result_t;

diff_stats_result_t* git2_diff_stats(diff_t* d) {
    if (d == NULL || d->diff == NULL) return NULL;
    if (git_diff_get_stats_ptr == NULL) {
        git2_load_diff_functions();
    }
    if (git_diff_get_stats_ptr == NULL) return NULL;

    git_diff_stats *stats = NULL;
    int err = git_diff_get_stats_ptr(&stats, d->diff);
    if (err != 0) return NULL;

    diff_stats_result_t *result = (diff_stats_result_t*)malloc(sizeof(diff_stats_result_t));
    result->files_changed = git_diff_stats_files_changed_ptr ? git_diff_stats_files_changed_ptr(stats) : 0;
    result->insertions = git_diff_stats_insertions_ptr ? git_diff_stats_insertions_ptr(stats) : 0;
    result->deletions = git_diff_stats_deletions_ptr ? git_diff_stats_deletions_ptr(stats) : 0;

    if (git_diff_stats_free_ptr) git_diff_stats_free_ptr(stats);

    return result;
}

void git2_diff_stats_free(diff_stats_result_t* stats) {
    if (stats != NULL) free(stats);
}

int32_t git2_diff_stats_is_null(diff_stats_result_t* stats) {
    return stats == NULL ? 1 : 0;
}

int32_t git2_diff_stats_files_changed(diff_stats_result_t* stats) {
    return stats ? (int32_t)stats->files_changed : 0;
}

int32_t git2_diff_stats_insertions(diff_stats_result_t* stats) {
    return stats ? (int32_t)stats->insertions : 0;
}

int32_t git2_diff_stats_deletions(diff_stats_result_t* stats) {
    return stats ? (int32_t)stats->deletions : 0;
}

// ===== Blob =====

typedef struct git_blob git_blob;

static int (*git_blob_lookup_ptr)(git_blob **blob, git_repository *repo, const git_oid *id) = NULL;
static void (*git_blob_free_ptr)(git_blob *blob) = NULL;
static const void* (*git_blob_rawcontent_ptr)(const git_blob *blob) = NULL;
static int64_t (*git_blob_rawsize_ptr)(const git_blob *blob) = NULL;
static int (*git_blob_is_binary_ptr)(const git_blob *blob) = NULL;
static const git_oid* (*git_blob_id_ptr)(const git_blob *blob) = NULL;

int32_t git2_load_blob_functions(void) {
    if (libgit2_handle == NULL) return -1;

    git_blob_lookup_ptr = dlsym(libgit2_handle, "git_blob_lookup");
    git_blob_free_ptr = dlsym(libgit2_handle, "git_blob_free");
    git_blob_rawcontent_ptr = dlsym(libgit2_handle, "git_blob_rawcontent");
    git_blob_rawsize_ptr = dlsym(libgit2_handle, "git_blob_rawsize");
    git_blob_is_binary_ptr = dlsym(libgit2_handle, "git_blob_is_binary");
    git_blob_id_ptr = dlsym(libgit2_handle, "git_blob_id");

    return (git_blob_lookup_ptr && git_blob_free_ptr && git_blob_rawcontent_ptr) ? 0 : -1;
}

// ===== Tree =====

typedef struct git_tree git_tree;
typedef struct git_tree_entry git_tree_entry;

static int (*git_tree_lookup_ptr)(git_tree **out, git_repository *repo, const git_oid *id) = NULL;
static void (*git_tree_free_ptr)(git_tree *tree) = NULL;
static size_t (*git_tree_entrycount_ptr)(const git_tree *tree) = NULL;
static const git_tree_entry* (*git_tree_entry_byindex_ptr)(const git_tree *tree, size_t idx) = NULL;
static const git_tree_entry* (*git_tree_entry_byname_ptr)(const git_tree *tree, const char *filename) = NULL;
static const char* (*git_tree_entry_name_ptr)(const git_tree_entry *entry) = NULL;
static const git_oid* (*git_tree_entry_id_ptr)(const git_tree_entry *entry) = NULL;
static int (*git_tree_entry_type_ptr)(const git_tree_entry *entry) = NULL;
static int (*git_commit_tree_ptr)(git_tree **tree_out, const git_commit *commit) = NULL;

int32_t git2_load_tree_functions(void) {
    if (libgit2_handle == NULL) return -1;

    git_tree_lookup_ptr = dlsym(libgit2_handle, "git_tree_lookup");
    git_tree_free_ptr = dlsym(libgit2_handle, "git_tree_free");
    git_tree_entrycount_ptr = dlsym(libgit2_handle, "git_tree_entrycount");
    git_tree_entry_byindex_ptr = dlsym(libgit2_handle, "git_tree_entry_byindex");
    git_tree_entry_byname_ptr = dlsym(libgit2_handle, "git_tree_entry_byname");
    git_tree_entry_name_ptr = dlsym(libgit2_handle, "git_tree_entry_name");
    git_tree_entry_id_ptr = dlsym(libgit2_handle, "git_tree_entry_id");
    git_tree_entry_type_ptr = dlsym(libgit2_handle, "git_tree_entry_type");
    git_commit_tree_ptr = dlsym(libgit2_handle, "git_commit_tree");

    return (git_tree_lookup_ptr && git_tree_free_ptr) ? 0 : -1;
}

// Tree wrapper
typedef struct {
    git_tree *tree;
} tree_t;

tree_t* git2_commit_tree(git_commit* commit) {
    if (git_commit_tree_ptr == NULL) {
        git2_load_tree_functions();
    }
    if (git_commit_tree_ptr == NULL) return NULL;

    git_tree *tree = NULL;
    int err = git_commit_tree_ptr(&tree, commit);
    if (err != 0) return NULL;

    tree_t *result = (tree_t*)malloc(sizeof(tree_t));
    result->tree = tree;
    return result;
}

void git2_tree_free(tree_t* t) {
    if (t != NULL) {
        if (t->tree != NULL && git_tree_free_ptr != NULL) {
            git_tree_free_ptr(t->tree);
        }
        free(t);
    }
}

int32_t git2_tree_is_null(tree_t* t) {
    return t == NULL ? 1 : 0;
}

int32_t git2_tree_entrycount(tree_t* t) {
    if (t == NULL || git_tree_entrycount_ptr == NULL) return 0;
    return (int32_t)git_tree_entrycount_ptr(t->tree);
}

moonbit_bytes_t git2_tree_entry_name_at(tree_t* t, int32_t idx) {
    if (t == NULL || git_tree_entry_byindex_ptr == NULL || git_tree_entry_name_ptr == NULL) {
        return moonbit_make_bytes(0, 0);
    }
    const git_tree_entry *entry = git_tree_entry_byindex_ptr(t->tree, idx);
    if (entry == NULL) return moonbit_make_bytes(0, 0);
    const char *name = git_tree_entry_name_ptr(entry);
    return cstring_to_bytes(name);
}

// Object type constants (from libgit2)
#define GIT_OBJECT_BLOB 3
#define GIT_OBJECT_TREE 4

int32_t git2_tree_entry_type_at(tree_t* t, int32_t idx) {
    if (t == NULL || git_tree_entry_byindex_ptr == NULL || git_tree_entry_type_ptr == NULL) {
        return -1;
    }
    const git_tree_entry *entry = git_tree_entry_byindex_ptr(t->tree, idx);
    if (entry == NULL) return -1;
    return git_tree_entry_type_ptr(entry);
}

moonbit_bytes_t git2_tree_entry_id_at(tree_t* t, int32_t idx) {
    if (t == NULL || git_tree_entry_byindex_ptr == NULL || git_tree_entry_id_ptr == NULL) {
        return moonbit_make_bytes(0, 0);
    }
    const git_tree_entry *entry = git_tree_entry_byindex_ptr(t->tree, idx);
    if (entry == NULL) return moonbit_make_bytes(0, 0);
    const git_oid *oid = git_tree_entry_id_ptr(entry);
    if (oid == NULL) return moonbit_make_bytes(0, 0);

    char buf[GIT_OID_HEXSZ + 1];
    git_oid_tostr_ptr(buf, sizeof(buf), oid);
    return cstring_to_bytes(buf);
}

// ===== Tag =====

typedef struct git_tag git_tag;

static int (*git_tag_list_ptr)(void *tag_names, git_repository *repo) = NULL;
static int (*git_tag_lookup_ptr)(git_tag **out, git_repository *repo, const git_oid *id) = NULL;
static void (*git_tag_free_ptr)(git_tag *tag) = NULL;
static const char* (*git_tag_name_ptr)(const git_tag *tag) = NULL;
static const char* (*git_tag_message_ptr)(const git_tag *tag) = NULL;
static const git_oid* (*git_tag_target_id_ptr)(const git_tag *tag) = NULL;

// git_strarray structure (for tag_list)
typedef struct {
    char **strings;
    size_t count;
} git_strarray;

static void (*git_strarray_dispose_ptr)(git_strarray *array) = NULL;

int32_t git2_load_tag_functions(void) {
    if (libgit2_handle == NULL) return -1;

    git_tag_list_ptr = dlsym(libgit2_handle, "git_tag_list");
    git_tag_lookup_ptr = dlsym(libgit2_handle, "git_tag_lookup");
    git_tag_free_ptr = dlsym(libgit2_handle, "git_tag_free");
    git_tag_name_ptr = dlsym(libgit2_handle, "git_tag_name");
    git_tag_message_ptr = dlsym(libgit2_handle, "git_tag_message");
    git_tag_target_id_ptr = dlsym(libgit2_handle, "git_tag_target_id");
    git_strarray_dispose_ptr = dlsym(libgit2_handle, "git_strarray_dispose");

    return (git_tag_list_ptr) ? 0 : -1;
}

// Returns tag count
int32_t git2_tag_count(git_repository* repo) {
    if (git_tag_list_ptr == NULL) {
        git2_load_tag_functions();
    }
    if (git_tag_list_ptr == NULL) return 0;

    git_strarray tags;
    int err = git_tag_list_ptr(&tags, repo);
    if (err != 0) return 0;

    int32_t count = (int32_t)tags.count;
    if (git_strarray_dispose_ptr) git_strarray_dispose_ptr(&tags);
    return count;
}

// Tag list iterator
typedef struct {
    char **names;
    size_t count;
    size_t current;
} tag_list_t;

tag_list_t* git2_tag_list(git_repository* repo) {
    if (git_tag_list_ptr == NULL) {
        git2_load_tag_functions();
    }
    if (git_tag_list_ptr == NULL) return NULL;

    git_strarray tags;
    int err = git_tag_list_ptr(&tags, repo);
    if (err != 0) return NULL;

    tag_list_t *result = (tag_list_t*)malloc(sizeof(tag_list_t));
    result->count = tags.count;
    result->current = 0;

    // Copy strings
    if (tags.count > 0) {
        result->names = (char**)malloc(sizeof(char*) * tags.count);
        for (size_t i = 0; i < tags.count; i++) {
            result->names[i] = strdup(tags.strings[i]);
        }
    } else {
        result->names = NULL;
    }

    if (git_strarray_dispose_ptr) git_strarray_dispose_ptr(&tags);
    return result;
}

void git2_tag_list_free(tag_list_t* list) {
    if (list != NULL) {
        if (list->names != NULL) {
            for (size_t i = 0; i < list->count; i++) {
                free(list->names[i]);
            }
            free(list->names);
        }
        free(list);
    }
}

int32_t git2_tag_list_is_null(tag_list_t* list) {
    return list == NULL ? 1 : 0;
}

int32_t git2_tag_list_count(tag_list_t* list) {
    return list ? (int32_t)list->count : 0;
}

moonbit_bytes_t git2_tag_list_name_at(tag_list_t* list, int32_t idx) {
    if (list == NULL || idx < 0 || (size_t)idx >= list->count) {
        return moonbit_make_bytes(0, 0);
    }
    return cstring_to_bytes(list->names[idx]);
}

// ===== Remote =====

static int (*git_remote_list_ptr)(git_strarray *out, git_repository *repo) = NULL;
static int (*git_remote_lookup_ptr)(void **out, git_repository *repo, const char *name) = NULL;
static void (*git_remote_free_ptr)(void *remote) = NULL;
static const char* (*git_remote_name_ptr)(const void *remote) = NULL;
static const char* (*git_remote_url_ptr)(const void *remote) = NULL;
static const char* (*git_remote_pushurl_ptr)(const void *remote) = NULL;

int32_t git2_load_remote_functions(void) {
    if (libgit2_handle == NULL) return -1;

    git_remote_list_ptr = dlsym(libgit2_handle, "git_remote_list");
    git_remote_lookup_ptr = dlsym(libgit2_handle, "git_remote_lookup");
    git_remote_free_ptr = dlsym(libgit2_handle, "git_remote_free");
    git_remote_name_ptr = dlsym(libgit2_handle, "git_remote_name");
    git_remote_url_ptr = dlsym(libgit2_handle, "git_remote_url");
    git_remote_pushurl_ptr = dlsym(libgit2_handle, "git_remote_pushurl");

    return (git_remote_list_ptr) ? 0 : -1;
}

// Remote list
typedef struct {
    char **names;
    size_t count;
} remote_list_t;

remote_list_t* git2_remote_list(git_repository* repo) {
    if (git_remote_list_ptr == NULL) {
        git2_load_remote_functions();
    }
    if (git_remote_list_ptr == NULL) return NULL;

    git_strarray remotes;
    int err = git_remote_list_ptr(&remotes, repo);
    if (err != 0) return NULL;

    remote_list_t *result = (remote_list_t*)malloc(sizeof(remote_list_t));
    result->count = remotes.count;

    if (remotes.count > 0) {
        result->names = (char**)malloc(sizeof(char*) * remotes.count);
        for (size_t i = 0; i < remotes.count; i++) {
            result->names[i] = strdup(remotes.strings[i]);
        }
    } else {
        result->names = NULL;
    }

    if (git_strarray_dispose_ptr) git_strarray_dispose_ptr(&remotes);
    return result;
}

void git2_remote_list_free(remote_list_t* list) {
    if (list != NULL) {
        if (list->names != NULL) {
            for (size_t i = 0; i < list->count; i++) {
                free(list->names[i]);
            }
            free(list->names);
        }
        free(list);
    }
}

int32_t git2_remote_list_is_null(remote_list_t* list) {
    return list == NULL ? 1 : 0;
}

int32_t git2_remote_list_count(remote_list_t* list) {
    return list ? (int32_t)list->count : 0;
}

moonbit_bytes_t git2_remote_list_name_at(remote_list_t* list, int32_t idx) {
    if (list == NULL || idx < 0 || (size_t)idx >= list->count) {
        return moonbit_make_bytes(0, 0);
    }
    return cstring_to_bytes(list->names[idx]);
}

// Remote info
typedef struct {
    void *remote;
} remote_t;

remote_t* git2_remote_lookup(git_repository* repo, moonbit_bytes_t name) {
    if (git_remote_lookup_ptr == NULL) {
        git2_load_remote_functions();
    }
    if (git_remote_lookup_ptr == NULL) return NULL;

    char* name_str = bytes_to_cstring(name);
    void *remote = NULL;
    int err = git_remote_lookup_ptr(&remote, repo, name_str);
    free(name_str);

    if (err != 0) return NULL;

    remote_t *result = (remote_t*)malloc(sizeof(remote_t));
    result->remote = remote;
    return result;
}

void git2_remote_free(remote_t* r) {
    if (r != NULL) {
        if (r->remote != NULL && git_remote_free_ptr != NULL) {
            git_remote_free_ptr(r->remote);
        }
        free(r);
    }
}

int32_t git2_remote_is_null(remote_t* r) {
    return r == NULL ? 1 : 0;
}

moonbit_bytes_t git2_remote_name(remote_t* r) {
    if (r == NULL || git_remote_name_ptr == NULL) {
        return moonbit_make_bytes(0, 0);
    }
    const char *name = git_remote_name_ptr(r->remote);
    return cstring_to_bytes(name);
}

moonbit_bytes_t git2_remote_url(remote_t* r) {
    if (r == NULL || git_remote_url_ptr == NULL) {
        return moonbit_make_bytes(0, 0);
    }
    const char *url = git_remote_url_ptr(r->remote);
    return cstring_to_bytes(url);
}

moonbit_bytes_t git2_remote_pushurl(remote_t* r) {
    if (r == NULL || git_remote_pushurl_ptr == NULL) {
        return moonbit_make_bytes(0, 0);
    }
    const char *url = git_remote_pushurl_ptr(r->remote);
    return cstring_to_bytes(url);
}

// ===== Config =====

typedef struct git_config git_config;

static int (*git_repository_config_ptr)(git_config **out, git_repository *repo) = NULL;
static void (*git_config_free_ptr)(git_config *cfg) = NULL;
static int (*git_config_get_string_buf_ptr)(void *out, const git_config *cfg, const char *name) = NULL;

// git_buf structure
typedef struct {
    char *ptr;
    size_t reserved;
    size_t size;
} git_buf;

static void (*git_buf_dispose_ptr)(git_buf *buffer) = NULL;

int32_t git2_load_config_functions(void) {
    if (libgit2_handle == NULL) return -1;

    git_repository_config_ptr = dlsym(libgit2_handle, "git_repository_config");
    git_config_free_ptr = dlsym(libgit2_handle, "git_config_free");
    git_config_get_string_buf_ptr = dlsym(libgit2_handle, "git_config_get_string_buf");
    git_buf_dispose_ptr = dlsym(libgit2_handle, "git_buf_dispose");

    return (git_repository_config_ptr && git_config_get_string_buf_ptr) ? 0 : -1;
}

moonbit_bytes_t git2_config_get_string(git_repository* repo, moonbit_bytes_t name) {
    if (git_repository_config_ptr == NULL) {
        git2_load_config_functions();
    }
    if (git_repository_config_ptr == NULL || git_config_get_string_buf_ptr == NULL) {
        return moonbit_make_bytes(0, 0);
    }

    git_config *cfg = NULL;
    int err = git_repository_config_ptr(&cfg, repo);
    if (err != 0) return moonbit_make_bytes(0, 0);

    char* name_str = bytes_to_cstring(name);
    git_buf buf = {0};
    err = git_config_get_string_buf_ptr(&buf, cfg, name_str);
    free(name_str);

    moonbit_bytes_t result;
    if (err == 0 && buf.ptr != NULL) {
        result = cstring_to_bytes(buf.ptr);
        if (git_buf_dispose_ptr) git_buf_dispose_ptr(&buf);
    } else {
        result = moonbit_make_bytes(0, 0);
    }

    if (git_config_free_ptr) git_config_free_ptr(cfg);
    return result;
}

// ===== Blob API (実装) =====

// Helper to parse hex string to git_oid
static int (*git_oid_fromstr_ptr)(git_oid *out, const char *str) = NULL;

int32_t git2_load_oid_functions(void) {
    if (libgit2_handle == NULL) return -1;
    git_oid_fromstr_ptr = dlsym(libgit2_handle, "git_oid_fromstr");
    return git_oid_fromstr_ptr ? 0 : -1;
}

typedef struct {
    git_blob *blob;
} blob_t;

blob_t* git2_blob_lookup(git_repository* repo, moonbit_bytes_t oid_str) {
    if (git_blob_lookup_ptr == NULL) {
        git2_load_blob_functions();
    }
    if (git_oid_fromstr_ptr == NULL) {
        git2_load_oid_functions();
    }
    if (git_blob_lookup_ptr == NULL || git_oid_fromstr_ptr == NULL) return NULL;

    char* oid_cstr = bytes_to_cstring(oid_str);
    git_oid oid;
    int err = git_oid_fromstr_ptr(&oid, oid_cstr);
    free(oid_cstr);
    if (err != 0) return NULL;

    git_blob *blob = NULL;
    err = git_blob_lookup_ptr(&blob, repo, &oid);
    if (err != 0) return NULL;

    blob_t *result = (blob_t*)malloc(sizeof(blob_t));
    result->blob = blob;
    return result;
}

void git2_blob_free(blob_t* b) {
    if (b != NULL) {
        if (b->blob != NULL && git_blob_free_ptr != NULL) {
            git_blob_free_ptr(b->blob);
        }
        free(b);
    }
}

int32_t git2_blob_is_null(blob_t* b) {
    return b == NULL ? 1 : 0;
}

int64_t git2_blob_rawsize(blob_t* b) {
    if (b == NULL || git_blob_rawsize_ptr == NULL) return 0;
    return git_blob_rawsize_ptr(b->blob);
}

int32_t git2_blob_is_binary(blob_t* b) {
    if (b == NULL || git_blob_is_binary_ptr == NULL) return 0;
    return git_blob_is_binary_ptr(b->blob);
}

moonbit_bytes_t git2_blob_content(blob_t* b) {
    if (b == NULL || git_blob_rawcontent_ptr == NULL || git_blob_rawsize_ptr == NULL) {
        return moonbit_make_bytes(0, 0);
    }
    const void *content = git_blob_rawcontent_ptr(b->blob);
    int64_t size = git_blob_rawsize_ptr(b->blob);
    if (content == NULL || size <= 0) {
        return moonbit_make_bytes(0, 0);
    }
    moonbit_bytes_t result = moonbit_make_bytes((int)size, 0);
    memcpy(result, content, size);
    return result;
}

// ===== Index API =====

typedef struct git_index git_index;

static int (*git_repository_index_ptr)(git_index **out, git_repository *repo) = NULL;
static void (*git_index_free_ptr)(git_index *index) = NULL;
static int (*git_index_add_bypath_ptr)(git_index *index, const char *path) = NULL;
static int (*git_index_remove_bypath_ptr)(git_index *index, const char *path) = NULL;
static int (*git_index_write_ptr)(git_index *index) = NULL;
static int (*git_index_write_tree_ptr)(git_oid *out, git_index *index) = NULL;
static size_t (*git_index_entrycount_ptr)(const git_index *index) = NULL;
static int (*git_index_read_ptr)(git_index *index, int force) = NULL;

int32_t git2_load_index_functions(void) {
    if (libgit2_handle == NULL) return -1;

    git_repository_index_ptr = dlsym(libgit2_handle, "git_repository_index");
    git_index_free_ptr = dlsym(libgit2_handle, "git_index_free");
    git_index_add_bypath_ptr = dlsym(libgit2_handle, "git_index_add_bypath");
    git_index_remove_bypath_ptr = dlsym(libgit2_handle, "git_index_remove_bypath");
    git_index_write_ptr = dlsym(libgit2_handle, "git_index_write");
    git_index_write_tree_ptr = dlsym(libgit2_handle, "git_index_write_tree");
    git_index_entrycount_ptr = dlsym(libgit2_handle, "git_index_entrycount");
    git_index_read_ptr = dlsym(libgit2_handle, "git_index_read");

    return (git_repository_index_ptr && git_index_add_bypath_ptr && git_index_write_ptr) ? 0 : -1;
}

typedef struct {
    git_index *index;
    git_repository *repo;
} index_t;

index_t* git2_index_open(git_repository* repo) {
    if (git_repository_index_ptr == NULL) {
        git2_load_index_functions();
    }
    if (git_repository_index_ptr == NULL) return NULL;

    git_index *index = NULL;
    int err = git_repository_index_ptr(&index, repo);
    if (err != 0) return NULL;

    index_t *result = (index_t*)malloc(sizeof(index_t));
    result->index = index;
    result->repo = repo;
    return result;
}

void git2_index_free(index_t* idx) {
    if (idx != NULL) {
        if (idx->index != NULL && git_index_free_ptr != NULL) {
            git_index_free_ptr(idx->index);
        }
        free(idx);
    }
}

int32_t git2_index_is_null(index_t* idx) {
    return idx == NULL ? 1 : 0;
}

int32_t git2_index_add_bypath(index_t* idx, moonbit_bytes_t path) {
    if (idx == NULL || git_index_add_bypath_ptr == NULL) return -1;
    char* path_str = bytes_to_cstring(path);
    int err = git_index_add_bypath_ptr(idx->index, path_str);
    free(path_str);
    return err;
}

int32_t git2_index_remove_bypath(index_t* idx, moonbit_bytes_t path) {
    if (idx == NULL || git_index_remove_bypath_ptr == NULL) return -1;
    char* path_str = bytes_to_cstring(path);
    int err = git_index_remove_bypath_ptr(idx->index, path_str);
    free(path_str);
    return err;
}

int32_t git2_index_write(index_t* idx) {
    if (idx == NULL || git_index_write_ptr == NULL) return -1;
    return git_index_write_ptr(idx->index);
}

int32_t git2_index_entrycount(index_t* idx) {
    if (idx == NULL || git_index_entrycount_ptr == NULL) return 0;
    return (int32_t)git_index_entrycount_ptr(idx->index);
}

int32_t git2_index_read(index_t* idx) {
    if (idx == NULL || git_index_read_ptr == NULL) return -1;
    return git_index_read_ptr(idx->index, 1);
}

// Write tree from index and return OID string
moonbit_bytes_t git2_index_write_tree(index_t* idx) {
    if (idx == NULL || git_index_write_tree_ptr == NULL) {
        return moonbit_make_bytes(0, 0);
    }
    git_oid tree_oid;
    int err = git_index_write_tree_ptr(&tree_oid, idx->index);
    if (err != 0) {
        return moonbit_make_bytes(0, 0);
    }
    char buf[GIT_OID_HEXSZ + 1];
    git_oid_tostr_ptr(buf, sizeof(buf), &tree_oid);
    return cstring_to_bytes(buf);
}

// ===== Signature API =====

static int (*git_signature_now_ptr)(git_signature **out, const char *name, const char *email) = NULL;
static int (*git_signature_default_ptr)(git_signature **out, git_repository *repo) = NULL;
static void (*git_signature_free_ptr)(git_signature *sig) = NULL;

int32_t git2_load_signature_functions(void) {
    if (libgit2_handle == NULL) return -1;

    git_signature_now_ptr = dlsym(libgit2_handle, "git_signature_now");
    git_signature_default_ptr = dlsym(libgit2_handle, "git_signature_default");
    git_signature_free_ptr = dlsym(libgit2_handle, "git_signature_free");

    return (git_signature_now_ptr) ? 0 : -1;
}

typedef struct {
    git_signature *sig;
} signature_t;

signature_t* git2_signature_now(moonbit_bytes_t name, moonbit_bytes_t email) {
    if (git_signature_now_ptr == NULL) {
        git2_load_signature_functions();
    }
    if (git_signature_now_ptr == NULL) return NULL;

    char* name_str = bytes_to_cstring(name);
    char* email_str = bytes_to_cstring(email);

    git_signature *sig = NULL;
    int err = git_signature_now_ptr(&sig, name_str, email_str);
    free(name_str);
    free(email_str);

    if (err != 0) return NULL;

    signature_t *result = (signature_t*)malloc(sizeof(signature_t));
    result->sig = sig;
    return result;
}

signature_t* git2_signature_default(git_repository* repo) {
    if (git_signature_default_ptr == NULL) {
        git2_load_signature_functions();
    }
    if (git_signature_default_ptr == NULL) return NULL;

    git_signature *sig = NULL;
    int err = git_signature_default_ptr(&sig, repo);
    if (err != 0) return NULL;

    signature_t *result = (signature_t*)malloc(sizeof(signature_t));
    result->sig = sig;
    return result;
}

void git2_signature_free(signature_t* s) {
    if (s != NULL) {
        if (s->sig != NULL && git_signature_free_ptr != NULL) {
            git_signature_free_ptr(s->sig);
        }
        free(s);
    }
}

int32_t git2_signature_is_null(signature_t* s) {
    return s == NULL ? 1 : 0;
}

moonbit_bytes_t git2_signature_name(signature_t* s) {
    if (s == NULL || s->sig == NULL) {
        return moonbit_make_bytes(0, 0);
    }
    return cstring_to_bytes(s->sig->name);
}

moonbit_bytes_t git2_signature_email(signature_t* s) {
    if (s == NULL || s->sig == NULL) {
        return moonbit_make_bytes(0, 0);
    }
    return cstring_to_bytes(s->sig->email);
}

// ===== Commit Create API =====

static int (*git_commit_create_ptr)(
    git_oid *id,
    git_repository *repo,
    const char *update_ref,
    const git_signature *author,
    const git_signature *committer,
    const char *message_encoding,
    const char *message,
    const git_tree *tree,
    size_t parent_count,
    const git_commit **parents
) = NULL;

int32_t git2_load_commit_create_functions(void) {
    if (libgit2_handle == NULL) return -1;
    git_commit_create_ptr = dlsym(libgit2_handle, "git_commit_create");
    return git_commit_create_ptr ? 0 : -1;
}

// Create a commit and return the new commit OID
// This is simplified: creates commit with single parent (HEAD)
moonbit_bytes_t git2_commit_create(
    git_repository* repo,
    moonbit_bytes_t message,
    signature_t* author,
    signature_t* committer,
    moonbit_bytes_t tree_oid_str
) {
    if (git_commit_create_ptr == NULL) {
        git2_load_commit_create_functions();
    }
    if (git_oid_fromstr_ptr == NULL) {
        git2_load_oid_functions();
    }
    if (git_tree_lookup_ptr == NULL) {
        git2_load_tree_functions();
    }
    if (git_commit_create_ptr == NULL || git_oid_fromstr_ptr == NULL || git_tree_lookup_ptr == NULL) {
        return moonbit_make_bytes(0, 0);
    }
    if (author == NULL || committer == NULL) {
        return moonbit_make_bytes(0, 0);
    }

    // Parse tree OID
    char* tree_oid_cstr = bytes_to_cstring(tree_oid_str);
    git_oid tree_oid;
    int err = git_oid_fromstr_ptr(&tree_oid, tree_oid_cstr);
    free(tree_oid_cstr);
    if (err != 0) {
        return moonbit_make_bytes(0, 0);
    }

    // Lookup tree
    git_tree *tree = NULL;
    err = git_tree_lookup_ptr(&tree, repo, &tree_oid);
    if (err != 0) {
        return moonbit_make_bytes(0, 0);
    }

    // Get HEAD commit as parent
    git_commit *parent = NULL;
    git_reference *head_ref = NULL;
    size_t parent_count = 0;
    const git_commit **parents = NULL;

    if (git_repository_head_ptr != NULL) {
        err = git_repository_head_ptr(&head_ref, repo);
        if (err == 0 && head_ref != NULL) {
            const git_oid *parent_oid = git_reference_target_ptr(head_ref);
            if (parent_oid != NULL && git_commit_lookup_ptr != NULL) {
                oid_holder_t holder;
                memcpy(&holder.oid, parent_oid, sizeof(git_oid));
                holder.valid = 1;
                parent = git2_commit_lookup(repo, &holder);
                if (parent != NULL) {
                    parent_count = 1;
                    parents = (const git_commit**)&parent;
                }
            }
            git_reference_free_ptr(head_ref);
        }
    }

    // Create message string
    char* msg_str = bytes_to_cstring(message);

    // Create commit
    git_oid new_commit_oid;
    err = git_commit_create_ptr(
        &new_commit_oid,
        repo,
        "HEAD",  // update HEAD
        author->sig,
        committer->sig,
        NULL,    // UTF-8 encoding
        msg_str,
        tree,
        parent_count,
        parents
    );

    free(msg_str);
    if (tree != NULL && git_tree_free_ptr != NULL) {
        git_tree_free_ptr(tree);
    }
    if (parent != NULL && git_commit_free_ptr != NULL) {
        git_commit_free_ptr(parent);
    }

    if (err != 0) {
        return moonbit_make_bytes(0, 0);
    }

    char buf[GIT_OID_HEXSZ + 1];
    git_oid_tostr_ptr(buf, sizeof(buf), &new_commit_oid);
    return cstring_to_bytes(buf);
}

// ===== Checkout API =====

typedef struct git_checkout_options git_checkout_options;

static int (*git_checkout_head_ptr)(git_repository *repo, const git_checkout_options *opts) = NULL;
static int (*git_checkout_options_init_ptr)(git_checkout_options *opts, unsigned int version) = NULL;

#define GIT_CHECKOUT_OPTIONS_VERSION 1
#define GIT_CHECKOUT_SAFE 1
#define GIT_CHECKOUT_FORCE 2

int32_t git2_load_checkout_functions(void) {
    if (libgit2_handle == NULL) return -1;

    git_checkout_head_ptr = dlsym(libgit2_handle, "git_checkout_head");
    git_checkout_options_init_ptr = dlsym(libgit2_handle, "git_checkout_options_init");

    return git_checkout_head_ptr ? 0 : -1;
}

int32_t git2_checkout_head(git_repository* repo, int32_t force) {
    if (git_checkout_head_ptr == NULL) {
        git2_load_checkout_functions();
    }
    if (git_checkout_head_ptr == NULL) return -1;

    // Use NULL for default options, or we could init options
    // For simplicity, pass NULL which uses safe checkout
    return git_checkout_head_ptr(repo, NULL);
}

// ===== Reset API =====

static int (*git_reset_ptr)(git_repository *repo, const void *target, int reset_type, const git_checkout_options *checkout_opts) = NULL;
static int (*git_object_lookup_ptr)(void **object, git_repository *repo, const git_oid *id, int type) = NULL;
static void (*git_object_free_ptr)(void *object) = NULL;

#define GIT_RESET_SOFT  1
#define GIT_RESET_MIXED 2
#define GIT_RESET_HARD  3

#define GIT_OBJECT_COMMIT 1

int32_t git2_load_reset_functions(void) {
    if (libgit2_handle == NULL) return -1;

    git_reset_ptr = dlsym(libgit2_handle, "git_reset");
    git_object_lookup_ptr = dlsym(libgit2_handle, "git_object_lookup");
    git_object_free_ptr = dlsym(libgit2_handle, "git_object_free");

    return git_reset_ptr ? 0 : -1;
}

// ===== Repository Init API =====

static int (*git_repository_init_ptr)(git_repository **out, const char *path, unsigned int is_bare) = NULL;

int32_t git2_load_init_functions(void) {
    if (libgit2_handle == NULL) return -1;
    git_repository_init_ptr = dlsym(libgit2_handle, "git_repository_init");
    return git_repository_init_ptr ? 0 : -1;
}

git_repository* git2_repository_init(moonbit_bytes_t path, int32_t is_bare) {
    if (git_repository_init_ptr == NULL) {
        git2_load_init_functions();
    }
    if (git_repository_init_ptr == NULL) return NULL;

    char* path_str = bytes_to_cstring(path);
    git_repository* repo = NULL;
    int err = git_repository_init_ptr(&repo, path_str, is_bare);
    free(path_str);

    if (err != 0) return NULL;
    return repo;
}

// Reset to a commit (soft/mixed/hard)
// reset_type: 1=soft, 2=mixed, 3=hard
int32_t git2_reset(git_repository* repo, moonbit_bytes_t commit_oid_str, int32_t reset_type) {
    if (git_reset_ptr == NULL) {
        git2_load_reset_functions();
    }
    if (git_oid_fromstr_ptr == NULL) {
        git2_load_oid_functions();
    }
    if (git_reset_ptr == NULL || git_oid_fromstr_ptr == NULL || git_object_lookup_ptr == NULL) {
        return -1;
    }

    char* oid_cstr = bytes_to_cstring(commit_oid_str);
    git_oid oid;
    int err = git_oid_fromstr_ptr(&oid, oid_cstr);
    free(oid_cstr);
    if (err != 0) return -1;

    void *commit = NULL;
    err = git_object_lookup_ptr(&commit, repo, &oid, GIT_OBJECT_COMMIT);
    if (err != 0) return -1;

    err = git_reset_ptr(repo, commit, reset_type, NULL);

    if (git_object_free_ptr) git_object_free_ptr(commit);

    return err;
}
