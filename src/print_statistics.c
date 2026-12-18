# include "ft_ping.h"

void    print_firstline(t_ping_ctx *ping_ctx, char *ip_str) {
    fprintf(stdout, "PING %s (%s): 56 data bytes\n", ping_ctx->target_hostname, ip_str);
}

void    print_reply(t_ping_ctx *ping_ctx, t_icmp_packet recv_packet) {
    fprintf(stdout, "%lu bytes from %s: icmp_seq=%u ttl=%u time=%.3f ms\n", sizeof(recv_packet), ping_ctx->ip_str, recv_packet.hdr.sequence, ping_ctx->recv_ttl, ping_ctx->rtt);
}

void    print_results(t_ping_ctx *ping_ctx, t_icmp_packet recv_packet) {
    if (recv_packet.hdr.type == ECHO_REPLY) {	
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

void	print_statistics(t_ping_ctx *g_ctx) {
	fprintf(stdout, "--- %s ping statistics ---\n", g_ctx->target_hostname);
	fprintf(stdout, "%d packets transmitted, %d packets received, %d%% packet loss\n", g_ctx->sent_count, g_ctx->recv_count, 100 - (g_ctx->recv_count / g_ctx->sent_count) * 100);
	fprintf(stdout, "round-trip min/avg/max/stddev = %.3f/%.3f/%.3f/%d ms\n", g_ctx->rtt_min, g_ctx->rtt_sum / g_ctx->recv_count, g_ctx->rtt_max, 0);
}