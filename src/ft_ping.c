#include "ft_ping.h"

void    ping_loop(t_ping_ctx *ping_ctx) {
    t_icmp_packet   send_packet;
    t_icmp_packet   recv_packet;
    int seq = 0;
    char recvbuf[1024];
    ssize_t n;
    struct  sockaddr_in src_addr;
    socklen_t   addrlen = sizeof(src_addr);
    int got_reply = 0;
    struct timeval send_time, recv_time, now;
    long    elapsed_us;

    print_firstline(ping_ctx, ping_ctx->ip_str);

    while (!g_stop) {
        // reset values
        memset(&send_packet, 0, sizeof(t_icmp_packet));
        memset(&recvbuf, 0, 1024);
        memset(&recv_packet, 0, sizeof(t_icmp_packet));
        addrlen = sizeof(src_addr);
        got_reply = 0;

        // build icmp header, payload adn checksum accomplished
        build_icmp_packet(&send_packet, seq);

        // send icmp package
        gettimeofday(&send_time, NULL);
        if (sendto(ping_ctx->sockfd, &send_packet, sizeof(send_packet), 0, (struct sockaddr *)&ping_ctx->target_addr, sizeof(ping_ctx->target_addr)) < 0)
            fprintf(stderr, "sendto error\n");
        else
            ping_ctx->sent_count++;

        // recv icmp package
        while (!g_stop && !got_reply) {
            n = recvfrom(ping_ctx->sockfd, &recvbuf, sizeof(recvbuf), 0, (struct sockaddr *)&src_addr, &addrlen);
            if (n < 0) {
                if (errno != EAGAIN && errno != EWOULDBLOCK && errno != EINTR)
                    fprintf(stderr, "recvfrom error\n");
                break ;
            } else if (parse_ping_recv(recvbuf, ping_ctx, &recv_packet, n)
                    && is_my_reply(recv_packet, seq)) {
                gettimeofday(&recv_time, NULL);
                calc_rtt(ping_ctx, send_time, recv_time);
                print_results(ping_ctx, recv_packet);
                if (recv_packet.hdr.type == ECHO_REPLY)
                    ping_ctx->recv_count++;
                got_reply = 1;
            }
        }
        if (g_stop)
            break;
        seq++;
        gettimeofday(&now, NULL);
        elapsed_us = (now.tv_sec - send_time.tv_sec) * 1000000L + (now.tv_usec - send_time.tv_usec);
        if (elapsed_us < 1000000L && !g_stop)
            usleep(1000000L - elapsed_us);
    }
}

void    free_ftping(t_ping_ctx *ping_ctx) {
    if (!ping_ctx)
        return ;
    if (ping_ctx->target_hostname) {
        free(ping_ctx->target_hostname);
    }
    if (ping_ctx->sockfd > 0)
        close(ping_ctx->sockfd);
    free(ping_ctx);
}

int main(int argc, char **argv) {
    if (argc < 2) {
		fprintf(stderr, "ft_ping: missing host operand\n");
		fprintf(stderr, "Try 'ping --help' or 'ping --usage' for more information.\n");
        return 64;
    }
    t_ping_ctx  *ping_ctx;
    ping_ctx = malloc(sizeof(t_ping_ctx));
    if (!ping_ctx) {
        fprintf(stderr, "malloc failed\n");
        return 1;
    }
    memset(ping_ctx, 0, sizeof(t_ping_ctx));
    ping_ctx->send_ttl = 64;
    ping_ctx->rtt_max = -1;
    ping_ctx->rtt_min = DBL_MAX;
    ping_ctx->sockfd = -1;
    int ret = parse_ping_args(argc - 1, argv + 1, ping_ctx);
    if (ret != 0) {
        free_ftping(ping_ctx);
        return ret;
    }
    if (ping_ctx->opt == HELP) {
		print_usage();
        free_ftping(ping_ctx);
        return 0;
    }
    if (!init_socket(ping_ctx)) {
        free_ftping(ping_ctx);
        return 1;
    }
    if (!init_ttl(ping_ctx)) {
        free_ftping(ping_ctx);
        return 1;
    }
    if (!init_timeout(ping_ctx)) {
        free_ftping(ping_ctx);
        return 1;
    }
    init_signal(ping_ctx);
    ping_loop(ping_ctx);
    ret = (ping_ctx->recv_count == 0) ? 1 : 0;
    print_packets(ping_ctx);
    if (ret == 1) {
        free_ftping(ping_ctx);
        return ret;
    }
    print_statistics(ping_ctx);
    free_ftping(ping_ctx);
    return ret;
}