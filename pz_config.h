#ifndef __PZ_CONFIG_H__
#define __PZ_CONFIG_H__

typedef int (*pz_config_cb)(void *arg);

typedef enum {
    PZ_CONFIG_STRING,
    PZ_CONFIG_NUMBER32,
    PZ_CONFIG_NUMBER64,
    PZ_CONFIG_IPADDRESS,
    PZ_CONFIG_NIPADDRESS,
    PZ_CONFIG_BOOLEAN,
    PZ_CONFIG_SECOND,
}pz_config_parser_type;

#define PZ_CONFIG_VALUE 0x1<<7

struct pz_config_element_t{
    char *name;
    pz_config_cb cb;
    pz_config_parser_type type;
};

struct pz_config_key_t {
    char *name;
    char *value;
    uint32_t switch2[2];  // 0: name_switch 1: value_switch, all: value_range_switch
    struct pz_config_key_t* next;
};

typedef int (*pz_view_config_cb)(void **arg, int count);
struct pz_config_view_t {
    struct pz_config_view_t *child;
    struct pz_config_view_t *next;
    struct pz_config_key_t *head;
    pz_view_config_cb cb;
    char *name;
    int level;
};

typedef int (*pz_filter_cb)(void **arg, int count);

enum {
    parser_normal = 0,
    parser_plugin,
};

int ParserLocalConfig(char* expect_file);
int DeInitPZConfig();
int InitPZConfig(struct pz_config_element_t *parser, int pz_conut);
int RegisterPZConfigParser(char* name, pz_config_cb cb, pz_config_parser_type type);
char *GetValue4mPa3x(char *path);
int RegisterPZConfigView(char* format, pz_view_config_cb cb, int count);
#endif