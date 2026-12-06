# include "ft_ping.h"

void    print_firstline(t_ping_ctx *ping_ctx, char *ip_str) {
    fprintf(stdout, "PING %s (%s): 56 data bytes\n", ping_ctx->target_hostname, ip_str);
}

void    print_reply(t_ping_ctx *ping_ctx, t_icmp_packet recv_packet) {
    fprintf(stdout, "%lu bytes from %s: icmp_seq=%u ttl=%u time=0.000 ms\n", sizeof(recv_packet), ping_ctx->ip_str, recv_packet.hdr.sequence, ping_ctx->recv_ttl);
}

void    print_results(t_ping_ctx *ping_ctx, t_icmp_packet recv_packet) {
    if (recv_packet.hdr.type == ECHO_REPLY) {
		if (ntohs(recv_packet.hdr.id) != (getpid() & 0xFFFF))
			return ;	
		print_reply(ping_ctx, recv_packet);
		// printf("Reply\n");
	} else if (recv_packet.hdr.type == DESTINATION_UNREACHABLE) {
		// print_unreachable();
		printf("Unreachable\n");
	} else if (recv_packet.hdr.type == TIME_EXCEEDED) {
		// print_exceeded();
		printf("Exceeded\n");
	} else {
		printf("Invalid\n");
		// print_invalid();
	}
}