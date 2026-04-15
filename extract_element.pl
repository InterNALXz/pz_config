#!/usr/bin/perl
use strict;
use warnings;

# 从标准输入读取数据
my $input_text = "\"ip_addrsess\", \"port\", \"config_ip\", \"time_out\", \"log_level\", \"log_filepath\", \"auth_user\", \"remote_control\", \"local_nic\", \"vlan_mtu\", \"thread_pool\", \"thread_cbind\"";
chomp $input_text;

# 移除所有引号和空格，然后分割字段
$input_text =~ s/["\s]//g;
my @fields = split(',', $input_text);

# 处理每个字段
foreach my $field (@fields) {
    # 根据字段名称模式推断类型和回调函数
    my ($type, $cb) = infer_type_and_callback($field);
    
    # 生成输出行
    print "{.name = \"$field\", .type = $type, .cb = $cb},\n";
}

# 根据字段名称推断类型和回调函数的子程序
sub infer_type_and_callback {
    my $field = shift;
    
    # 根据常见模式推断类型
    if ($field =~ /(?:ip|addr)/i) {
        return ('PZ_CONFIG_IPADDRESS', 'tr_ip_address_config');
    }
    elsif ($field =~ /port/i) {
        return ('PZ_CONFIG_PORT', 'tr_port_config');
    }
    elsif ($field =~ /time/i) {
        return ('PZ_CONFIG_TIME', 'tr_time_config');
    }
    elsif ($field =~ /bool/i) {
        return ('PZ_CONFIG_BOOL', 'tr_bool_config');
    }
    elsif ($field =~ /int/i) {
        return ('PZ_CONFIG_INT', 'tr_int_config');
    }
    elsif ($field =~ /float|double/i) {
        return ('PZ_CONFIG_FLOAT', 'tr_float_config');
    }
    elsif ($field =~ /path|dir|file/i) {
        return ('PZ_CONFIG_PATH', 'tr_path_config');
    }
    else {
        # 默认处理
        return ('PZ_CONFIG_STRING', 'tr_string_config');
    }
}