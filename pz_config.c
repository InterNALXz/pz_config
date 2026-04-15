#include <stdio.h>
#include <unistd.h>
#include <string.h>
#include <errno.h>
#include <stdlib.h>
#include <arpa/inet.h>
#include "pz_config.h"

#define CONFIG_FILE_NAME "local_server.pz"

#define STATIC_CONFIG_PATH "/usr/local/" CONFIG_FILE_NAME

#define TMP_PATH "./"

#define STRTOK ":;"

static struct pz_config_parser_t{
    struct pz_config_element_t element;
    struct pz_config_parser_t *next;
    struct pz_config_parser_t *last;
}* pz_config_parser = NULL;

// #define DEBUG

#ifdef DEBUG 
#define DEBUG_PRINT printf
#else
#define DEBUG_PRINT
#endif

struct pz_config_view_t pz_main = {0};

int RegisterPZConfigParser(char* name, pz_config_cb cb, pz_config_parser_type type)
{
    struct pz_config_element_t element = {0};
    element.name = strdup(name);
    element.cb = cb;
    element.type = type;
    int ret = 0;

    if (pz_config_parser == NULL) {
        ret = InitPZConfig(&element, 0);
    } else {
        if (pz_config_parser->last == NULL) {
            return -1;
        } else {
            if (pz_config_parser->last->next == NULL) {
                pz_config_parser->last->next = malloc(sizeof(struct pz_config_element_t));
                if (pz_config_parser->last->next == NULL) {
                    return -1;
                }
            }
            memcpy(&pz_config_parser->last->next, &element, sizeof(struct pz_config_element_t));
            pz_config_parser->last = pz_config_parser->last->next;
        }
    }

    return ret;
}

struct pz_config_view_parser_t {
    struct pz_config_view_parser_t *child;
    struct pz_config_view_parser_t *next;
    char *name;
    int mode;
    uint8_t *value;
    int layer;
};

struct pz_config_view_parser_s {
    struct pz_config_view_parser_t *now;
    struct pz_config_view_parser_s *next;
    struct pz_config_view_parser_s *last;
    pz_view_config_cb cb;
    int count;
    int match_count;
};

struct pz_config_view_parser_s pz_view_parser = {NULL, NULL, NULL, NULL};

int InsertParserIn(struct pz_config_view_parser_s *gin)
{
    if (gin == NULL) {
        return -1;
    }
    if (pz_view_parser.last == NULL) {
        pz_view_parser.last = gin;
        pz_view_parser.next = gin;
    } else {
        pz_view_parser.last->next = gin;
        pz_view_parser.last = gin;
    }
    return 0;
}
// “interface->ens33->(mtu&priority)”
char *PFort = "->";
int ParserFormat(char* format, int count, struct pz_config_view_parser_t **parser)
{
    DEBUG_PRINT("ParserFormat<%s>\n", format);
    struct pz_config_view_parser_t *tmp = NULL;
    struct pz_config_view_parser_t *now = NULL;
    if (format == NULL) {
        return -1;
    }
    char *p = format;
    char *q = p;
    int mode = 1;
    int layer = 0;
    while (*p != '\0') {
        if (memcmp(p, PFort, 2) == 0) {
            if (now == NULL) {
                now = malloc(sizeof(struct pz_config_view_parser_t));
                if (now == NULL) {
                    return -1;
                }
                memset(now, 0, sizeof(struct pz_config_view_parser_t));
                now->name = malloc(p - q + 1);
                if (now->name == NULL) {
                    return -1;
                }
                memcpy(now->name, q, p - q);
                now->name[p - q] = '\0';

                tmp = now;
                now->layer = layer;
                layer++;
            } else {
                now->child = malloc(sizeof(struct pz_config_view_parser_t));
                if (now->child == NULL) {
                    return -1;
                }
                memset(now->child, 0, sizeof(struct pz_config_view_parser_t));
                now->child->name = malloc(p - q + 1);
                if (now->child->name == NULL) {
                    return -1;
                }
                memcpy(now->child->name, q, p - q);
                now->child->name[p - q] = '\0';

                now = now->child;
                now->layer = layer;
                layer++;
            }
            p += 2;
            q = p;
            continue;
        }

        if (*p == '(') {
            p++;
            q = p;
            mode = 2;
            continue;
        }

        if (*p == ')' || *p == '&') {
            if (q == p) {
                return -1;
            }
            if (mode == 2) {
                now->child = malloc(sizeof(struct pz_config_view_parser_t));
                if (now->child == NULL) {
                    return -1;
                }
                memset(now->child, 0, sizeof(struct pz_config_view_parser_t));
                now->child->name = malloc(p - q + 1);
                if (now->child->name == NULL) {
                    return -1;
                }
                memcpy(now->child->name, q, p - q);
                now->child->name[p - q] = '\0';
                now = now->child;
                now->mode = 1;
                now->layer = layer;
                layer++;
                mode = 1;
                q = p + 1;
            } else {
                now->next = malloc(sizeof(struct pz_config_view_parser_t));
                if (now->next == NULL) {
                    return -1;
                }
                memset(now->next, 0, sizeof(struct pz_config_view_parser_t));
                now->next->name = malloc(p - q + 1);
                if (now->next->name == NULL) {
                    return -1;
                }
                memcpy(now->next->name, q, p - q);
                now->next->name[p - q] = '\0';
                now = now->next;
                now->layer = layer;
                layer++;
                now->mode = 1;
                q = p + 1;
            }
        }
        p++;
    }
    *parser = tmp;
    return 0;
}

int PrintPZConfigView(struct pz_config_view_parser_t *parser)
{
    if (parser == NULL) {
        return 0;
    }
    DEBUG_PRINT("%s\n", parser->name);
    PrintPZConfigView(parser->child);
    PrintPZConfigView(parser->next);
    return 0;
}

// #define PZ_DEBUG
int RegisterPZConfigView(char* format, pz_view_config_cb cb, int count)
{
    struct pz_config_view_parser_t *parser = NULL;
    ParserFormat(format, count, &parser);
#ifdef PZ_DEBUG
    PrintPZConfigView(parser);
#endif
    struct pz_config_view_parser_s *now = NULL;
    if (cb != NULL) {
        now = malloc(sizeof(struct pz_config_view_parser_s));
        if (now == NULL) {
            return -1;
        }
        now->cb = cb;
        now->next = NULL;
        now->now = parser;
        now->match_count = count;
        now->count = 0;
        InsertParserIn(now);
    }
    return 0;
}

//"ebpf_program->(@attach_program=probe_slot_channel&function)"
int RegisterFilterByKey(char* format, pz_filter_cb cb, int count)
{

}

int InitPZConfig(struct pz_config_element_t *parser, int pz_conut)
{
    pz_main.name = "pz_main";
    pz_config_parser = malloc(sizeof(struct pz_config_parser_t));
    if (pz_config_parser == NULL) {
        return -1;
    }
    memset(pz_config_parser, 0, sizeof(struct pz_config_parser_t));
    pz_config_parser->last = pz_config_parser;
    if (parser == NULL) {
        return 0;
    } else {
        struct pz_config_parser_t *tmp = pz_config_parser;
        for (; pz_conut > 0; pz_conut--) {
            tmp->element.name = strdup(parser->name);
            tmp->element.type = parser->type;
            tmp->element.cb = parser->cb; // do not verify, when used verify
            tmp->next = malloc(sizeof(struct pz_config_parser_t));
            if (tmp->next == NULL) {
                return -1;
            }
            memset(tmp->next, 0, sizeof(struct pz_config_parser_t));
            pz_config_parser->last = tmp;
            tmp = tmp->next;
            parser++;
        }
    }
    return 0;
}

int ReleaseViewResource(struct pz_config_view_t *view_s)
{
    if (view_s == NULL) {
        return 0;
    }
    ReleaseViewResource(view_s->child);
    ReleaseViewResource(view_s->next);
    struct pz_config_key_t *head = view_s->head;
    while (head)
    {
        struct pz_config_key_t *head_n = head->next;
        free(head->name);
        free(head->value);
        free(head);
        head = head_n;
        /* code */
    }
    
    free(view_s->name);
    free(view_s);
    return 0;
}

int DeInitPZConfig()
{
    struct pz_config_parser_t *tmp = pz_config_parser;
    while (tmp) {
        struct pz_config_parser_t *tmp_n = tmp->next;
        if (tmp) {
            if (tmp->element.name)
                free(tmp->element.name);
            free(tmp);
        }
        tmp = tmp_n;
    }

    struct pz_config_view_t *view_s = &pz_main;
    ReleaseViewResource(view_s->child);
    return 0;
}

static char* EatSpace(char* string, char** data, int *offct)
{
    if (string == NULL)
        return NULL;

    int k = strlen(string);
    int i = 0;
    for (i; i < k; i++) {
        if ((string[i] != ' ') && (string[i] != '\t')) {
            *data += k + 1;
            return &string[i];
        }
        if(string[i] == '\t') {
            *offct += 4;
        } else {
            *offct += 1;
        }
    }
    *data += k + 1;

    return NULL;
}

static int AddViewToSuite(struct pz_config_view_t **view_s, struct pz_config_view_t *view_o)
{
    if (view_o->level == 0) {
        if (*view_s == NULL) {
            pz_main.child = view_o;
            *view_s = view_o;
        } else {
            (*view_s)->next = view_o;
            *view_s = view_o;
        }
        memset(view_s + 1, 0, sizeof(struct pz_config_view_t*)*7);

        return 0;
    }

    if (view_s[view_o->level-1] == NULL) {
        return -1;
    }
    memset(view_s +view_o->level+ 1, 0, sizeof(struct pz_config_view_t*)*(7-view_o->level));

    if (view_s[view_o->level] == NULL) {
        view_s[view_o->level-1]->child = view_o;
        view_s[view_o->level] = view_o;
    } else {
        view_s[view_o->level]->next = view_o;
        view_s[view_o->level] = view_o;
    }
    return 0;
}

static int plevel = 0;
static int PrintViewInner(struct pz_config_view_t *view_s)
{
    if (view_s == NULL) {
        return 0;
    }

    DEBUG_PRINT("%s %d C%d\n", view_s->name, view_s->level, plevel);
    struct pz_config_key_t *vkey = view_s->head;
    while (vkey) {
        DEBUG_PRINT("Value:%s %s\n", vkey->name,  vkey->value);
        vkey = vkey->next;
    }
    plevel++;
    PrintViewInner(view_s->child);
    plevel--;
    PrintViewInner(view_s->next);
    return 0;
}

int PrintViewAll()
{
    struct pz_config_view_t *view_s = pz_main.child;
    PrintViewInner(view_s);
    return 0;
}

int ViewDealQuaData(char **quadata, int num, struct pz_config_view_t *view_s)
{
    // DEBUG_PRINT("ViewDealQuaData:%d\n", num);
    if (num == 0) {
        return 0;
    }
    num--;
    struct pz_config_view_t *view_o = view_s;
    int index = 0;
    for (;index<num-1;index++) {
        view_o->child = (struct pz_config_view_t*)malloc(sizeof(struct pz_config_view_t));
        memset(view_o->child, 0, sizeof(struct pz_config_view_t));
        view_o->child->level = view_o->level + 1;
        view_o->child->name = strdup(quadata[index]);
        view_o = view_o->child;
    }

    if (view_o->head == NULL) {
        view_o->head = (struct pz_config_key_t*)malloc(sizeof(struct pz_config_key_t));
        memset(view_o->head, 0, sizeof(struct pz_config_key_t));
        if (index == num-1) {
            view_o->head->name = strdup(quadata[index]);
            index++;
        }
        view_o->head->value = strdup(quadata[index]);
    } else {
        struct pz_config_key_t *key_o = view_o->head;
        while (key_o->next != NULL) {
            key_o = key_o->next;
        }
        key_o->next = (struct pz_config_key_t*)malloc(sizeof(struct pz_config_key_t));
        memset(key_o->next, 0, sizeof(struct pz_config_key_t));
        if (index == num-1) {
            key_o->next->name = strdup(quadata[index]);
            index++;
        }
        key_o->next->value = strdup(quadata[index]);
    }

    return 0;
}

#define PATH_TOKEN "/|"
char *GetValue4mPa3x(char *path) {
    char *path_sec[16] = {0};
    int offset = 0;
    char *token_link = strdup(path);
    char *ttmp = token_link;
    int offset_link = strlen(token_link);

    while (token_link != NULL) {
        char *token = strtok(token_link, PATH_TOKEN);
        if (token == NULL) {
            break;
        }
        path_sec[offset++] = token;
        token_link += strlen(token);
        offset_link -= strlen(token);
        if (offset_link > offset-1) {
            token_link += 1;
        }
    }
    struct pz_config_view_t *view_s = pz_main.child;
    int link_offset = 0;

    while (view_s != NULL) {
        if (strcmp(view_s->name, path_sec[link_offset]) == 0) {
            if (link_offset == offset-1) {
                free(ttmp);
                if (view_s->head == NULL) {
                    return NULL;
                }
                return view_s->head->value;
            }
            view_s = view_s->child;
            link_offset++;
        } else {
            view_s = view_s->next;
        }
    }
    free(ttmp);

    return NULL;
}

static int ValueToSecond(char *value)
{
    int value_len = strlen(value);
    char *tmp = strdup(value);
    char *tmp_link = tmp;
    int second = 0;
    int offset = 0;
    for (int i = 0; i < value_len; i++) {
        if (tmp[offset] == 'h') {
            second += atoi(tmp) * 3600;
            tmp[offset] = '\0';
            tmp += offset+1;
            offset = 0;
        } else if (tmp[offset] == 'm') {
            second += atoi(tmp) * 60;
            tmp[offset] = '\0';
            tmp += offset+1;
            offset = 0;
        } else if (tmp[offset] == 's') {
            second += atoi(tmp);
            tmp[offset] = '\0';
            tmp += offset+1;
            offset = 0;
        } else {
            offset++;
        }
    }

    free(tmp_link);
    return second;
}

static int SwitchValueByType(pz_config_parser_type type, struct pz_config_key_t *data)
{
    char *value = data->value;
    pz_config_parser_type tmp_type = type;
    tmp_type &= ~(PZ_CONFIG_VALUE);
    switch (tmp_type) {
        case PZ_CONFIG_NUMBER32:
            data->switch2[1] = atoi(value);
            return atoi(value);
        case PZ_CONFIG_IPADDRESS: {
            struct in_addr addr;

            inet_pton(AF_INET, value, &addr);
            data->switch2[1] = addr.s_addr;
            return addr.s_addr;
        }
        case PZ_CONFIG_NIPADDRESS: {
            struct in_addr addr;

            inet_pton(AF_INET, data->name, &addr);
            data->switch2[0] = addr.s_addr;
            return data->switch2[0];
        }
        case PZ_CONFIG_BOOLEAN: {
            int bool_ean = 0;
            if (strcmp(value, "true") == 0) {
                bool_ean = 1;
            }
            if (strcmp(value, "yes") == 0) {
                bool_ean = 1;
            }
            if (strcmp(value, "on") == 0) {
                bool_ean = 1;
            }
            if (strcmp(value, "enable") == 0) {
                bool_ean = 1;
            }
            data->switch2[1] = bool_ean;
            return bool_ean;
        }
        case PZ_CONFIG_SECOND:
            data->switch2[1] = ValueToSecond(value);
            return data->switch2[1];
        default:
            return 0;
    }
    return -1;
}

static int ViewPreCallBack(struct pz_config_view_t *view, struct pz_config_parser_t *config)
{
    if (config == NULL) {
        return 0;
    }
    if (strcmp(view->name, config->element.name) != 0) {
        DEBUG_PRINT("error: %s != %s\n", view->name, config->element.name);
        return -1;
    }

    if (config->element.cb == NULL) {
        return 0;
    }
    struct pz_config_key_t *last_key = view->head;

    while (last_key != NULL) {
        if (last_key->next == NULL) {
            break;
        }
        last_key = last_key->next;
    }
    if (last_key == NULL) {
        return 0;
    }
    void *data = last_key->value;
    int switch_data = 0;

    if (config->element.type != PZ_CONFIG_STRING) {
        switch_data = SwitchValueByType(config->element.type, last_key);
        data = &switch_data;
        if (config->element.type & PZ_CONFIG_VALUE) {
            data = last_key;
        }
    }

    return config->element.cb(data);
}

static int ViewExecCallBack(struct pz_config_view_t **view_ar)
{
    int i = 0;
    struct pz_config_view_parser_s *view_parser = &pz_view_parser;
    struct pz_config_view_parser_t *cmp_p = view_parser->now;
    struct pz_config_view_parser_t *head_n = NULL;

    int mode = 0;

    // while (view_parser) {
    //     for (i = 0; view_ar[i] != NULL; i++) {
    //         int len_less = strlen(cmp_p->name)>= strlen(view_ar[i]->name)?strlen(view_ar[i]->name):strlen(cmp_p->name);
    //         if (memcmp(view_ar[i]->name, cmp_p->name, len_less) == 0) {

    //         }
            
    //     }
    //     view_parser = view_parser->next;
    // }

    while (view_ar[i] != NULL) {
        while (view_parser) {

            if (cmp_p == NULL) {
                // if (mode == 2) {
                //     return 0;
                // }
                view_parser = view_parser->next;
                i = 0;
                mode = 0;
                head_n = NULL;
                if (view_parser == NULL) {
                    return 0;
                } 
                cmp_p = view_parser->now;
                continue;
            }
            DEBUG_PRINT("cmp_p->name = %s, V[%d], <%s>\n", cmp_p->name, i, view_ar[i]->name);
            if (cmp_p->name == NULL) {
                continue;
            }
            int len_less = strlen(cmp_p->name)>= strlen(view_ar[i]->name)?strlen(view_ar[i]->name):strlen(cmp_p->name);
            if (memcmp(view_ar[i]->name, cmp_p->name, len_less) == 0) {
                mode = 1;
                view_ar[i]->cb = view_parser->cb;
                if (cmp_p->mode) {
                    cmp_p->value = view_ar[i]->head->value;
                    DEBUG_PRINT("End Match <%s> Value is %s, VP %s Count %d VNow %d\n", cmp_p->name, cmp_p->value, view_parser->now->name, view_parser->match_count, view_parser->count);

                    view_parser->count++;
                    if (view_parser->count == view_parser->match_count) {
                        if (head_n == NULL) {
                            head_n = cmp_p;
                        }
                        char *value_array[10];
                        int index = 0;
                        DEBUG_PRINT("Count Need Over!HeaderN %s\n", head_n->name);
                        for ( ; head_n; head_n = head_n->next) {
                            DEBUG_PRINT("HeadN %s V %s\n", head_n->name, head_n->value);
                            value_array[index] = head_n->value;
                            index++;
                        }
                        if (view_parser->cb)
                            view_parser->cb((void **)value_array, view_parser->match_count);
                        view_parser->count = 0;
                    }
                    return 0;
                }
                struct pz_config_view_parser_t *tmp_p = cmp_p->child;
                if (tmp_p == NULL) {
                    if (head_n == NULL) {
                        head_n = cmp_p;
                    }
                    cmp_p = cmp_p->next;
                    mode = 2;
                    break;
                } else {
                    cmp_p = tmp_p;
                    break;
                }
            } else if (mode) {
                struct pz_config_view_parser_t *tmp_p = cmp_p->child;
                if (tmp_p == NULL) {
                    if (head_n == NULL) {
                        head_n = cmp_p;
                    }
                    cmp_p = cmp_p->next;
                    mode = 2;
                    continue;;
                } else {
                    cmp_p = tmp_p;
                    continue;
                }
            } else {
                view_parser = view_parser->next;
                if (view_parser == NULL) {
                    return 0;
                }
                cmp_p = view_parser->now;
                head_n = NULL;
                mode = 0;
                i = 0;
            }
        }
        i++;
    }
    return 0;
}

static char plugin_data[1500];
static int plugin_offset;
int ParserLocalConfig(char* expect_file)
{
    char* config_file = expect_file;
    struct pz_config_view_t *view_s = &pz_main;
    struct pz_config_view_t *view_ar[8] = {0};
    if (config_file == NULL) {
        if (access(STATIC_CONFIG_PATH, R_OK)) {
            DEBUG_PRINT("Stable Config File Not Exist.\n");
            config_file = TMP_PATH CONFIG_FILE_NAME;
        } else {
            config_file = STATIC_CONFIG_PATH;
        }
    }

    FILE* fp = fopen(config_file, "r");
    if (fp == NULL) {
        DEBUG_PRINT("Dynamic Config File Not Exit!  Check \"local_server.pz\"! Cause:%s\n", strerror(errno));
        return -1;
    }

    char data[256] = {0};
    char* tmp = NULL;
    int loop_order = 0;
    int i;
    int ret = 0;
    char* flut = data;
    plugin_offset = 0;

    int parser_mode = parser_normal;
    struct pz_config_parser_t *config = pz_config_parser;
    pz_config_cb cb = NULL;
    pz_config_parser_type type = PZ_CONFIG_STRING;
    
    char *store_value[16] = {0};
    int store_enc = 0;
    while (fgets(data, 256, fp)) {
        if ((data[0] == '#') || (data[0] == '\n')) {
            continue;
        }
        flut = data;
        flut[strlen(flut) - 1] = '\0';

        if ((flut[0] == 'p') && (flut[12] == '-') && (flut[13] == '>')) {
            parser_mode = parser_plugin;
            DEBUG_PRINT("In Plugin Mode:[%s]\n", flut);
            continue;
        }

        if ((flut[0] == '<') && (flut[1] == '-') && (flut[12] == 'r')) {
            parser_mode = parser_normal;
            DEBUG_PRINT("Out Plugin Mode:[%s]\n", flut);
            continue;
        }

        if (parser_mode == parser_plugin) {
            memcpy(plugin_data + plugin_offset, flut, strlen(flut));
            plugin_offset += strlen(flut);
            continue;
        }

        tmp = strtok(flut, STRTOK);
        int offset = 0;

        tmp = EatSpace(tmp, &flut, &offset);
        if (tmp == NULL) {
            goto process_value;
        }
        struct pz_config_view_t *view = malloc(sizeof(struct pz_config_view_t));
        memset(view, 0, sizeof(struct pz_config_view_t));
        view->level = offset/4;
        view->name = strdup(tmp);

        AddViewToSuite(view_ar, view);

        DEBUG_PRINT("View:[%s], O%d\n", tmp, offset);
        for (config = pz_config_parser; config; config = config->next) {
            if (config->element.name == NULL) {
                continue;
            }
            if (memcmp(tmp, config->element.name, strlen(config->element.name)) == 0) {
                cb = config->element.cb;
                type = config->element.type;
                break;
            }
        }

    process_value:
        memset(store_value, 0, 16);
        store_enc = 0;
        tmp = strtok(flut, STRTOK);
        offset = 0;
        tmp = EatSpace(tmp, &flut, &offset);
        while (tmp) {
            if (tmp == NULL) {
                break;
            }
            store_value[store_enc++] = tmp;

            // if (config && config->element.name)
            //     DEBUG_PRINT("[%s]<%d>:%s\n", config->element.name, store_enc, tmp);

            // DEBUG_PRINT("[%d] %s\n", store_enc, tmp);
            
            tmp = strtok(flut, STRTOK);
            offset = 0;
            tmp = EatSpace(tmp, &flut, &offset);
        }
        ViewDealQuaData(store_value, store_enc, view);
        if (ViewPreCallBack(view, config)!= 0) {
            DEBUG_PRINT("ViewPreCallBack %s fail\n", config->element.name);
        }
        ViewExecCallBack(&view_ar);

        continue;
    }
#ifdef PZ_DEBUG
    PrintViewAll();
#endif

config_end:

    fclose(fp);

    return ret;
}