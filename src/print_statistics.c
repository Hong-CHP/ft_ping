# include "ft_ping.h"

void    print_firstline(t_ping_ctx *ping_ctx, char *ip_str) {
    fprintf(stdout, "PING %s (%s): 56 data bytes\n", ping_ctx->target_hostname, ip_str);
}

void    print_reply(t_ping_ctx *ping_ctx, t_icmp_packet *recv_packet) {
    fprintf(stdout, "%lu bytes from %s: icmp_seq=%u ttl=%u time=0.000 ms\n", sizeof(recv_packet), ping_ctx->ip_str, recv_packet->hdr.sequence, ping_ctx->recv_ttl);
}