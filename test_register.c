#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include "pz_config.h"

int tr_ip_address_config(void *arg)
{
    // TODO
    uint32_t ip = *(uint32_t *)arg;
    printf("ip = %d\n", ip);
    return 0;
}

int tr_port_config(void *arg)
{
    // TODO
    return 0;
}

int tr_config_ip_config(void *arg)
{
    // TODO
    // uint32_t ip = *(uint32_t *)arg;
    // printf("ip = %d\n", ip);
    struct pz_config_key_t *ip_str = (struct pz_config_key_t *)arg;
    printf("ip_str = %s, %s %x\n", ip_str->name, ip_str->value, ip_str->switch2[0]);
    return 0;
}

int tr_time_out_config(void *arg)
{
    // TODO
    int timeout = *(int *)arg;
    printf("timeout = %d\n", timeout);
    return 0;
}

int tr_log_level_config(void *arg)
{
    // TODO
    return 0;
}

int tr_log_filepath_config(void *arg)
{
    // TODO
    return 0;
}

int tr_auth_user_config(void *arg)
{
    // TODO
    return 0;
}

int tr_remote_control_config(void *arg)
{
    // TODO
    return 0;
}

int tr_local_nic_config(void *arg)
{
    // TODO
    return 0;
}

int tr_vlan_mtu_config  (void *arg)
{
    // TODO
    return 0;
}

int tr_thread_pool_config(void *arg)
{
    // TODO
    return 0;
}

int tr_thread_cbind_config(void *arg)
{
    // TODO
    return 0;
}

int tr_unicast_mac_config(void *arg)
{
    // TODO
    return 0;
}

int tr_function_config(void *arg)
{
    // TODO
    char *func = (char *)arg;
    printf("func = %s\n", func);
    return 0;
}

static struct pz_config_element_t config_table[] = {
    {.name = "ip_addrsess", .type = PZ_CONFIG_IPADDRESS, .cb = tr_ip_address_config},
    {.name = "port", .type = PZ_CONFIG_NUMBER32, .cb = tr_port_config},
    {.name = "config_ip", .type = PZ_CONFIG_NIPADDRESS|PZ_CONFIG_VALUE, .cb = tr_config_ip_config},
    {.name = "time_out", .type = PZ_CONFIG_SECOND, .cb = tr_time_out_config},
    {.name = "log_level", .type = PZ_CONFIG_STRING, .cb = tr_log_level_config},
    {.name = "log_filepath", .type = PZ_CONFIG_STRING, .cb = tr_log_filepath_config},
    {.name = "auth_user", .type = PZ_CONFIG_STRING, .cb = tr_auth_user_config},
    {.name = "remote_control", .type = PZ_CONFIG_STRING, .cb = tr_remote_control_config},
    {.name = "local_nic", .type = PZ_CONFIG_STRING, .cb = tr_local_nic_config},
    {.name = "vlan_mtu", .type = PZ_CONFIG_STRING, .cb = tr_vlan_mtu_config},
    {.name = "thread_pool", .type = PZ_CONFIG_STRING, .cb = tr_thread_pool_config},
    {.name = "thread_cbind", .type = PZ_CONFIG_STRING, .cb = tr_thread_cbind_config},
    {.name = "unicast_mac", .type = PZ_CONFIG_STRING, .cb = tr_unicast_mac_config},
    {.name = "function", .type = PZ_CONFIG_STRING, .cb = tr_function_config},
};

int tr_Now_thread_cbind_config(void **value, int count)
{
    for (int i = 0; i < count; i++) {
        printf("value[%d] = %s\n", i, ((char **)value)[i]);
    }
    return 0;
}

int main()
{
    InitPZConfig(&config_table[0], 14);
    RegisterPZConfigView("interface->ens33->frame->(priority&mtu)", tr_Now_thread_cbind_config, 2);
    RegisterPZConfigView("interface->ens34->frame->(priority&mtu&size)", tr_Now_thread_cbind_config, 3);
    RegisterPZConfigView("ebpf_program->(binary_path&attach_program&retprobe)", tr_Now_thread_cbind_config, 3);
    RegisterPZConfigView("cap_element->element->(type&location&version&retprobe&offset)", tr_Now_thread_cbind_config, 5);
    ParserLocalConfig("./config.pz");
    char *value = GetValue4mPa3x("thread_cbind");
    printf("value = %s\n", value);
    value = GetValue4mPa3x("vlan_config/vlan_else/service/dhcp-deal");
    printf("value = %s\n", value);
    DeInitPZConfig();

    return 0;
}