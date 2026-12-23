# include "ft_ping.h"

void    print_firstline(t_ping_ctx *ping_ctx, char *ip_str) {
    if (ping_ctx->verbose == 1) {
        uint16_t id = htons(getpid());
        fprintf(stdout, "PING %s (%s): 56 data bytes, id 0x%04x = %d\n", ping_ctx->target_hostname, ip_str, id, id);
    }
    else
        fprintf(stdout, "PING %s (%s): 56 data bytes\n", ping_ctx->target_hostname, ip_str);
}

void    print_reply(t_ping_ctx *ping_ctx, t_icmp_packet recv_packet) {
    fprintf(stdout, "%lu bytes from %s: icmp_seq=%u ttl=%u time=%.3f ms\n", ping_ctx->recv_len, ping_ctx->ip_str, recv_packet.hdr.sequence, ping_ctx->recv_ttl, ping_ctx->rtt);
}

void    print_results(t_ping_ctx *ping_ctx, t_icmp_packet recv_packet) {
    struct sockaddr_in addr;
    char hostname[NI_MAXHOST];

    memset(&addr, 0, sizeof(addr));
    memset(&hostname, 0, NI_MAXHOST);
    addr.sin_family = AF_INET;
    inet_pton(AF_INET, ping_ctx->ip_str, &addr.sin_addr);

    getnameinfo((struct sockaddr *)&addr, sizeof(addr), hostname, sizeof(hostname), NULL, 0, NI_NAMEREQD);

    if (recv_packet.hdr.type == ECHO_REPLY) {
        if (hostname[0] != '\0')
            fprintf(stdout, "%lu bytes from %s (%s): icmp_seq=%u ttl=%u time=%.3f ms\n", ping_ctx->recv_len, hostname, ping_ctx->ip_str, recv_packet.hdr.sequence, ping_ctx->recv_ttl, ping_ctx->rtt);
        else
            fprintf(stdout, "%lu bytes from %s: icmp_seq=%u ttl=%u time=%.3f ms\n", ping_ctx->recv_len, ping_ctx->ip_str, recv_packet.hdr.sequence, ping_ctx->recv_ttl, ping_ctx->rtt);
    } else if (recv_packet.hdr.type == DESTINATION_UNREACHABLE) {
        if (hostname[0] != '\0')
            fprintf(stderr, "%lu bytes from %s (%s): Destination Host Unreachable\n", ping_ctx->recv_len, hostname, ping_ctx->ip_str);
        else    
            fprintf(stderr, "%lu bytes from %s: Destination Host Unreachable\n", ping_ctx->recv_len, ping_ctx->ip_str);
	} else if (recv_packet.hdr.type == TIME_EXCEEDED) {
        if (hostname[0] != '\0')
            fprintf(stderr, "%lu bytes from %s (%s): Time to live exceeded\n", ping_ctx->recv_len, hostname, ping_ctx->ip_str);
        else
		    fprintf(stderr, "%lu bytes from %s: Time to live exceeded\n", ping_ctx->recv_len, ping_ctx->ip_str);
	} else {
		fprintf(stderr, "Invalid option\n");
	}
}

void	print_statistics(t_ping_ctx *g_ctx) {
    double avg = g_ctx->rtt_sum / g_ctx->recv_count;
    double stddev = sqrt(g_ctx->rtt_sum_sq / g_ctx->recv_count - avg * avg);
	fprintf(stdout, "round-trip min/avg/max/stddev = %.3f/%.3f/%.3f/%.3f ms\n", g_ctx->rtt_min, g_ctx->rtt_sum / g_ctx->recv_count, g_ctx->rtt_max, stddev);
}

void    print_packets(t_ping_ctx *g_ctx) {
    int percent = 100 - (g_ctx->recv_count / g_ctx->sent_count) * 100;
    fprintf(stdout, "--- %s ping statistics ---\n", g_ctx->target_hostname);
    fprintf(stdout, "%d packets transmitted, %d packets received, %d%% packet loss\n", g_ctx->sent_count, g_ctx->recv_count, percent);
}

void print_usage(void)
{
    fprintf(stdout,
        "Usage: ping [OPTION...] HOST ...\n"
        "Send ICMP ECHO_REQUEST packets to network hosts.\n"
        "\n"
        " Options controlling ICMP request types:\n"
        "      --address              send ICMP_ADDRESS packets (root only)\n"
        "      --echo                 send ICMP_ECHO packets (default)\n"
        "      --mask                 same as --address\n"
        "      --timestamp            send ICMP_TIMESTAMP packets\n"
        "  -t, --type=TYPE            send TYPE packets\n"
        "\n"
        " Options valid for all request types:\n"
        "\n"
        "  -c, --count=NUMBER         stop after sending NUMBER packets\n"
        "  -d, --debug                set the SO_DEBUG option\n"
        "  -i, --interval=NUMBER      wait NUMBER seconds between sending each packet\n"
        "  -n, --numeric              do not resolve host addresses\n"
        "  -r, --ignore-routing       send directly to a host on an attached network\n"
        "      --ttl=N                specify N as time-to-live\n"
        "  -T, --tos=NUM              set type of service (TOS) to NUM\n"
        "  -v, --verbose              verbose output\n"
        "  -w, --timeout=N            stop after N seconds\n"
        "  -W, --linger=N             number of seconds to wait for response\n"
        "\n"
        " Options valid for --echo requests:\n"
        "\n"
        "  -f, --flood                flood ping (root only)\n"
        "      --ip-timestamp=FLAG    IP timestamp of type FLAG, which is one of\n"
        "                               \"tsonly\" and \"tsaddr\"\n"
        "  -l, --preload=NUMBER       send NUMBER packets as fast as possible before\n"
        "                               falling into normal mode of behavior (root only)\n"
        "  -p, --pattern=PATTERN      fill ICMP packet with given pattern (hex)\n"
        "  -q, --quiet                quiet output\n"
        "  -R, --route                record route\n"
        "  -s, --size=NUMBER          send NUMBER data octets\n"
        "\n"
        "  -?, --help                 give this help list\n"
        "      --usage                give a short usage message\n"
        "  -V, --version              print program version\n"
        "\n"
        "Mandatory or optional arguments to long options are also mandatory or optional\n"
        "for any corresponding short options.\n"
        "\n"
        "Options marked with (root only) are available only to superuser.\n"
        "\n"
        "Report bugs to <bug-inetutils@gnu.org>.\n"
    );
}