#include "ft_ping.h"
#include <ctype.h>

int contain_space_char(char *str) {
	while (*str) {
		if (isspace(*str))
			return 1;
		str++;
	}
	return 0;
}

void	get_option(char *option, t_ping_ctx *ping_ctx, char buf[4]) {
	memset(buf, 0, 3);
	if (!option[1]) {
		ping_ctx->opt = INVALID;
		fprintf(stderr, "ft_ping: unknown host\n");
		buf = "\0";
	}
	if (option[1] == '?') {
		ping_ctx->opt = HELP;
		buf = "-?";
	} else if (option[1] == 'v') {
		ping_ctx->verbose = 1;
		int i = 2;
		while (option[i]) {			
			if (option[i] == '?') {
				ping_ctx->opt = HELP;
				buf = "-?";
			} else if (option[i] != 'v') {
				ping_ctx->opt = INVALID;
				fprintf(stderr, "ft_ping: invalid option --'%c'\n", option[i]);
				fprintf(stderr, "Try 'ping --help' or 'ping --usage' for more information.\n");
				snprintf(buf, 3, "%c%c", '-', option[i]);
			}
			i++;
		}
		buf = "-v";
	} else if (option[1] == '-') {
		if (strncmp(option + 2, "ttl=", 4) == 0) {
			ping_ctx->opt = TTL;
			long long nb = atoll(option + 6);
			if (nb > 255)
				fprintf(stderr, "ft_ping: option value too big: %lld\n", nb);
			else if (nb <= 0)
				fprintf(stderr, "ft_ping: option value too small: %lld\n", nb);
			strcpy(buf, option + 6);
		} else if (strcmp(option + 2, "ttl") == 0)
			buf = "ttl";
		else {

		}
	} else {
		ping_ctx->opt = INVALID;
		fprintf(stderr, "ft_ping: invalid option --'%c'\n", option[1]);
		fprintf(stderr, "Try 'ping --help' or 'ping --usage' for more information.\n");
		snprintf(buf, 3, "%c%c", '-', option[1]);
	}
}

int	get_hostname(char *arg, t_ping_ctx *ping_ctx) {
	struct addrinfo hints;
	struct addrinfo *res;
	int	s;

	memset(&hints, 0, sizeof(hints));
	hints.ai_family = AF_INET;
	hints.ai_socktype = SOCK_RAW;

	s = getaddrinfo(arg, NULL, &hints, &res);
	if (s != 0)
		return (0);
	struct sockaddr_in *addr = (struct sockaddr_in *)res->ai_addr;
	ping_ctx->dest_ip = addr->sin_addr.s_addr;
	ping_ctx->target_addr = *addr;
	ping_ctx->target_hostname = strdup(arg);
	inet_ntop(AF_INET, &(ping_ctx->target_addr.sin_addr.s_addr), ping_ctx->ip_str, sizeof(ping_ctx->ip_str));

	freeaddrinfo(res);
	return (1);
}

int	parse_ping_args(int argc, char **argv, t_ping_ctx *ping_ctx) {
	char **tmp = argv;
	int invalid_ttl = 0;
	
	char *opt = malloc(1024);
	if (!opt) {
		perror("malloc error\n");
		return (1);
	}
	ping_ctx->opt = NO_OPT;
	while (*tmp) {
		if (!*tmp || *tmp[0] == '\0') {
			fprintf(stderr, "ft_ping: unknown host\n");
			return (1);
		}
		if ((*tmp)[0] == '-') {
			get_option(*tmp, ping_ctx, opt);
			if (opt[0] == '\0')
				return (1);
			else if (strcmp(opt, "-?") == 0) {
				if (ping_ctx->opt == TTL && invalid_ttl == 1) {
					fprintf(stderr, "(`-?' near `-?')\n");
					return (1);
				}
				return (0);
			}
			else if (argc == 1 && strcmp(opt, "-v") == 0 && ping_ctx->verbose == 1) {
				fprintf(stderr, "ft_ping: missing host operand\n");
				fprintf(stderr, "Try 'ping --help' or 'ping --usage' for more information.\n");
 				return (127);
			} else if (ping_ctx->opt == TTL && strcmp(opt, "ttl") == 0) {
				if (argc == 1) {
					fprintf(stderr, "ft_ping: option '--ttl' requires an argument\n");
					fprintf(stderr, "Try 'ping --help' or 'ping --usage' for more information.\n");
					return (64);
				}
				invalid_ttl = 1;
				fprintf(stderr, "ft_ping: invalid value ");
			}
			else if (strcmp(opt, "-v") != 0 ) {
				if (ping_ctx->opt == TTL && invalid_ttl == 1) {
					fprintf(stderr, "(`%s' near `%s')\n", opt, opt);
					return (1);
				}
				return (64);
			}
		} else {
			if (contain_space_char(*tmp)) {
				fprintf(stderr, "ft_ping: unknown host\n");
				return (1);
			}
			if (!get_hostname(*tmp, ping_ctx)) {
				fprintf(stderr, "ft_ping: unknow host\n");
				return (1);
			}
			if (ping_ctx->opt == TTL && invalid_ttl == 1) {
				fprintf(stderr, "(`%s' near `%s')\n", ping_ctx->target_hostname, ping_ctx->target_hostname);
				return (1);
			}
		}
		tmp++;
	}
	tmp = NULL;
	return (0);
}

int	parse_ping_recv(char *recvbuf, t_ping_ctx *ping_ctx, t_icmp_packet *recv_packet, ssize_t n) {
	struct iphdr *ip;
	ip = (struct iphdr *)recvbuf;
	
	int ip_len = ip->ihl * 4;
	if (n < (ip_len + (ssize_t)sizeof(t_icmphdr)))
		return 0;
	
	ping_ctx->recv_ttl = ip->ttl;
	ping_ctx->recv_len = n - ip_len;
	size_t cp = n - ip_len;
	if (cp > sizeof(*recv_packet))
		cp = sizeof(*recv_packet);
	
	memcpy(recv_packet, recvbuf + ip_len, cp);
	recv_packet->hdr.id = ntohs(recv_packet->hdr.id);
	recv_packet->hdr.sequence = ntohs(recv_packet->hdr.sequence);
	return 1;
}


int	is_my_reply(t_icmp_packet recv_packet, int seq) {
	return recv_packet.hdr.id == (getpid() & 0xFFFF)
		&& recv_packet.hdr.sequence == seq;
}

void	calc_rtt(t_ping_ctx *ping_ctx, struct timeval send_time, struct timeval recv_time) {
	ping_ctx->rtt = (double)(recv_time.tv_sec - send_time.tv_sec) * 1000 + (double)(recv_time.tv_usec - send_time.tv_usec) / 1000;
	if (ping_ctx->rtt > ping_ctx->rtt_max)
		ping_ctx->rtt_max = ping_ctx->rtt;
	if (ping_ctx->rtt < ping_ctx->rtt_min)
		ping_ctx->rtt_min = ping_ctx->rtt;
	ping_ctx->rtt_sum += ping_ctx->rtt;
	ping_ctx->rtt_sum_sq += ping_ctx->rtt * ping_ctx->rtt;
}