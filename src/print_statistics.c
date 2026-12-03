# include "ft_ping.h"

void    print_firstline(t_ping_ctx *ping_ctx) {
    fprintf(stdout, "PING %s (%u): 56 data bytes\n", ping_ctx->target_hostname, ping_ctx->dest_ip);
}

void    print_reply(t_ping_ctx *ping_ctx, t_icmp_packet *recv_packet) {
    fprintf(stdout, "%lu bytes from %u: icmp_seq=%u ttl=%u time=0.000 ms\n", sizeof(recv_packet), ping_ctx->dest_ip, recv_packet->hdr.sequence, ping_ctx->recv_ttl);
}