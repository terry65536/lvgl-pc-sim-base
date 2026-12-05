#include "nvs.h"
#include "nvs_flash.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* 内存 NVS + sim_nvs.dat 文件持久化。支持常用整数和 blob 类型。 */

#define SIM_NVS_FILE    "sim_nvs.dat"
#define SIM_NVS_MAGIC   "SIMNVS1"
#define SIM_NS_MAX      24
#define SIM_ENTRY_MAX   96
#define SIM_KEY_MAX     32
#define SIM_NS_NAME_MAX 32
#define SIM_VAL_MAX     8192

typedef struct {
    char     key[SIM_KEY_MAX];
    uint8_t  used;
    uint8_t  type;      /* 1=u8 2=u16 3=u32 4=blob */
    uint32_t len;
    uint8_t *data;
} sim_entry_t;

typedef struct {
    char        name[SIM_NS_NAME_MAX];
    uint8_t     used;
    int         count;
    sim_entry_t entries[SIM_ENTRY_MAX];
} sim_ns_t;

static sim_ns_t g_ns[SIM_NS_MAX];
static int      g_loaded = 0;

static void free_ns(sim_ns_t *ns)
{
    for (int i = 0; i < ns->count; i++) {
        free(ns->entries[i].data);
        ns->entries[i].data = NULL;
    }
    ns->count = 0;
    ns->used = 0;
}

static void clear_all(void)
{
    for (int i = 0; i < SIM_NS_MAX; i++) {
        if (g_ns[i].used) free_ns(&g_ns[i]);
        memset(&g_ns[i], 0, sizeof(g_ns[i]));
    }
}

static int save_file(void)
{
    FILE *f = fopen(SIM_NVS_FILE, "wb");
    if (!f) return -1;

    fwrite(SIM_NVS_MAGIC, 1, 8, f);

    uint32_t ns_count = 0;
    for (int i = 0; i < SIM_NS_MAX; i++) {
        if (g_ns[i].used) ns_count++;
    }
    fwrite(&ns_count, sizeof(ns_count), 1, f);

    for (int i = 0; i < SIM_NS_MAX; i++) {
        sim_ns_t *ns = &g_ns[i];
        if (!ns->used) continue;

        fwrite(ns->name, 1, SIM_NS_NAME_MAX, f);
        uint32_t cnt = (uint32_t)ns->count;
        fwrite(&cnt, sizeof(cnt), 1, f);

        for (int j = 0; j < ns->count; j++) {
            sim_entry_t *e = &ns->entries[j];
            fwrite(e->key, 1, SIM_KEY_MAX, f);
            fwrite(&e->type, 1, 1, f);
            fwrite(&e->len, sizeof(e->len), 1, f);
            if (e->len && e->data) fwrite(e->data, 1, e->len, f);
        }
    }

    fclose(f);
    return 0;
}

static int load_file(void)
{
    FILE *f = fopen(SIM_NVS_FILE, "rb");
    if (!f) return 0;

    char magic[8];
    if (fread(magic, 1, 8, f) != 8 || memcmp(magic, SIM_NVS_MAGIC, 8) != 0) {
        fclose(f);
        return 0;
    }

    uint32_t ns_count = 0;
    if (fread(&ns_count, sizeof(ns_count), 1, f) != 1 || ns_count > SIM_NS_MAX) {
        fclose(f);
        return 0;
    }

    for (uint32_t i = 0; i < ns_count; i++) {
        char name[SIM_NS_NAME_MAX];
        uint32_t cnt = 0;
        if (fread(name, 1, SIM_NS_NAME_MAX, f) != SIM_NS_NAME_MAX) break;
        if (fread(&cnt, sizeof(cnt), 1, f) != 1 || cnt > SIM_ENTRY_MAX) break;

        sim_ns_t *ns = NULL;
        for (int k = 0; k < SIM_NS_MAX; k++) {
            if (!g_ns[k].used) {
                ns = &g_ns[k];
                break;
            }
        }
        if (!ns) break;

        ns->used = 1;
        memcpy(ns->name, name, SIM_NS_NAME_MAX);
        ns->name[SIM_NS_NAME_MAX - 1] = 0;

        for (uint32_t j = 0; j < cnt; j++) {
            sim_entry_t *e = &ns->entries[ns->count];
            if (fread(e->key, 1, SIM_KEY_MAX, f) != SIM_KEY_MAX) break;
            e->key[SIM_KEY_MAX - 1] = 0;
            if (fread(&e->type, 1, 1, f) != 1) break;
            if (fread(&e->len, sizeof(e->len), 1, f) != 1) break;
            if (e->len > SIM_VAL_MAX) break;
            if (e->len) {
                e->data = (uint8_t *)malloc(e->len);
                if (!e->data) break;
                if (fread(e->data, 1, e->len, f) != e->len) {
                    free(e->data);
                    e->data = NULL;
                    break;
                }
            }
            e->used = 1;
            ns->count++;
        }
    }

    fclose(f);
    return 0;
}

static void ensure_loaded(void)
{
    if (g_loaded) return;
    g_loaded = 1;
    clear_all();
    load_file();
}

static sim_ns_t *find_ns(const char *name, int create)
{
    for (int i = 0; i < SIM_NS_MAX; i++) {
        if (g_ns[i].used && strcmp(g_ns[i].name, name) == 0) return &g_ns[i];
    }
    if (!create) return NULL;

    for (int i = 0; i < SIM_NS_MAX; i++) {
        if (!g_ns[i].used) {
            memset(&g_ns[i], 0, sizeof(g_ns[i]));
            g_ns[i].used = 1;
            strncpy(g_ns[i].name, name, SIM_NS_NAME_MAX - 1);
            return &g_ns[i];
        }
    }
    return NULL;
}

static sim_entry_t *find_entry(sim_ns_t *ns, const char *key, int create)
{
    if (!ns) return NULL;
    for (int i = 0; i < ns->count; i++) {
        if (ns->entries[i].used && strcmp(ns->entries[i].key, key) == 0) {
            return &ns->entries[i];
        }
    }
    if (!create || ns->count >= SIM_ENTRY_MAX) return NULL;

    sim_entry_t *e = &ns->entries[ns->count++];
    memset(e, 0, sizeof(*e));
    e->used = 1;
    strncpy(e->key, key, SIM_KEY_MAX - 1);
    return e;
}

static esp_err_t entry_set(sim_ns_t *ns, const char *key, uint8_t type,
                           const void *value, uint32_t len)
{
    if (!ns || !key) return ESP_ERR_INVALID_ARG;
    sim_entry_t *e = find_entry(ns, key, 1);
    if (!e) return ESP_ERR_NVS_NOT_ENOUGH_SPACE;
    if (len > SIM_VAL_MAX) return ESP_ERR_NVS_VALUE_TOO_LONG;

    uint8_t *copy = NULL;
    if (len) {
        copy = (uint8_t *)malloc(len);
        if (!copy) return ESP_ERR_NO_MEM;
        memcpy(copy, value, len);
    }
    free(e->data);
    e->data = copy;
    e->len = len;
    e->type = type;
    return ESP_OK;
}

esp_err_t nvs_flash_init(void)
{
    ensure_loaded();
    return ESP_OK;
}

esp_err_t nvs_flash_erase(void)
{
    ensure_loaded();
    clear_all();
    save_file();
    return ESP_OK;
}

esp_err_t nvs_open(const char *name, nvs_open_mode_t open_mode, nvs_handle_t *out_handle)
{
    ensure_loaded();
    if (!name || !out_handle) return ESP_ERR_INVALID_ARG;

    sim_ns_t *ns = find_ns(name, open_mode == NVS_READWRITE);
    if (!ns) return open_mode == NVS_READONLY ? ESP_ERR_NVS_NOT_FOUND : ESP_ERR_NO_MEM;

    *out_handle = ns;
    return ESP_OK;
}

void nvs_close(nvs_handle_t handle)
{
    (void)handle;
    if (g_loaded) save_file();
}

esp_err_t nvs_commit(nvs_handle_t handle)
{
    (void)handle;
    return save_file() == 0 ? ESP_OK : ESP_FAIL;
}

esp_err_t nvs_erase_key(nvs_handle_t handle, const char *key)
{
    sim_ns_t *ns = (sim_ns_t *)handle;
    if (!ns || !key) return ESP_ERR_INVALID_ARG;

    for (int i = 0; i < ns->count; i++) {
        if (ns->entries[i].used && strcmp(ns->entries[i].key, key) == 0) {
            free(ns->entries[i].data);
            for (int j = i; j + 1 < ns->count; j++) ns->entries[j] = ns->entries[j + 1];
            ns->count--;
            memset(&ns->entries[ns->count], 0, sizeof(ns->entries[0]));
            return ESP_OK;
        }
    }
    return ESP_ERR_NVS_NOT_FOUND;
}

esp_err_t nvs_erase_all(nvs_handle_t handle)
{
    sim_ns_t *ns = (sim_ns_t *)handle;
    if (!ns) return ESP_ERR_INVALID_ARG;
    free_ns(ns);
    ns->used = 1;
    return ESP_OK;
}

esp_err_t nvs_set_blob(nvs_handle_t handle, const char *key, const void *value, size_t length)
{
    return entry_set((sim_ns_t *)handle, key, 4, value, (uint32_t)length);
}

esp_err_t nvs_get_blob(nvs_handle_t handle, const char *key, void *out_value, size_t *length)
{
    sim_ns_t *ns = (sim_ns_t *)handle;
    if (!ns || !key || !length) return ESP_ERR_INVALID_ARG;
    sim_entry_t *e = find_entry(ns, key, 0);
    if (!e || e->type != 4) return ESP_ERR_NVS_NOT_FOUND;

    if (!out_value) {
        *length = e->len;
        return ESP_OK;
    }
    if (*length < e->len) {
        *length = e->len;
        return ESP_ERR_NVS_INVALID_LENGTH;
    }
    memcpy(out_value, e->data, e->len);
    *length = e->len;
    return ESP_OK;
}

static esp_err_t set_fixed(nvs_handle_t handle, const char *key, uint8_t type,
                           const void *value, uint32_t len)
{
    return entry_set((sim_ns_t *)handle, key, type, value, len);
}

static esp_err_t get_fixed(nvs_handle_t handle, const char *key, uint8_t type,
                           void *out, uint32_t len)
{
    sim_ns_t *ns = (sim_ns_t *)handle;
    if (!ns || !key || !out) return ESP_ERR_INVALID_ARG;
    sim_entry_t *e = find_entry(ns, key, 0);
    if (!e || e->type != type || e->len != len) return ESP_ERR_NVS_NOT_FOUND;
    memcpy(out, e->data, len);
    return ESP_OK;
}

esp_err_t nvs_set_u8(nvs_handle_t h, const char *k, uint8_t v)
{
    return set_fixed(h, k, 1, &v, 1);
}
esp_err_t nvs_get_u8(nvs_handle_t h, const char *k, uint8_t *v)
{
    return get_fixed(h, k, 1, v, 1);
}
esp_err_t nvs_set_u16(nvs_handle_t h, const char *k, uint16_t v)
{
    return set_fixed(h, k, 2, &v, 2);
}
esp_err_t nvs_get_u16(nvs_handle_t h, const char *k, uint16_t *v)
{
    return get_fixed(h, k, 2, v, 2);
}
esp_err_t nvs_set_u32(nvs_handle_t h, const char *k, uint32_t v)
{
    return set_fixed(h, k, 3, &v, 4);
}
esp_err_t nvs_get_u32(nvs_handle_t h, const char *k, uint32_t *v)
{
    return get_fixed(h, k, 3, v, 4);
}
esp_err_t nvs_set_i8(nvs_handle_t h, const char *k, int8_t v)
{
    return entry_set((sim_ns_t *)h, k, 1, &v, 1);
}
esp_err_t nvs_get_i8(nvs_handle_t h, const char *k, int8_t *v)
{
    return get_fixed(h, k, 1, v, 1);
}
esp_err_t nvs_set_i16(nvs_handle_t h, const char *k, int16_t v)
{
    return entry_set((sim_ns_t *)h, k, 2, &v, 2);
}
esp_err_t nvs_get_i16(nvs_handle_t h, const char *k, int16_t *v)
{
    return get_fixed(h, k, 2, v, 2);
}
esp_err_t nvs_set_i32(nvs_handle_t h, const char *k, int32_t v)
{
    return entry_set((sim_ns_t *)h, k, 3, &v, 4);
}
esp_err_t nvs_get_i32(nvs_handle_t h, const char *k, int32_t *v)
{
    return get_fixed(h, k, 3, v, 4);
}
