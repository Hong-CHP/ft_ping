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


void	get_option(char *option, t_ping_ctx *ping_ctx, char *buf) {
	if (!option[1]) {
		ping_ctx->opt = INVALID;
		fprintf(stderr, "ft_ping: unknown host\n");
		buf[0] = '\0';
	}
	if (option[1] == '?') {
		ping_ctx->opt = HELP;
		strcpy(buf, "-?");
	} else if (option[1] == 'v') {
		ping_ctx->verbose = 1;
		int i = 2;
		while (option[i]) {			
			if (option[i] == '?') {
				ping_ctx->opt = HELP;
				strcpy(buf, "-?");
			} else if (option[i] != 'v') {
				ping_ctx->opt = INVALID;
				fprintf(stderr, "ft_ping: invalid option --'%c'\n", option[i]);
				fprintf(stderr, "Try 'ping --help' or 'ping --usage' for more information.\n");
				snprintf(buf, 3, "%c%c", '-', option[i]);
			}
			i++;
		}
		strcpy(buf, "-v");
	} else if (option[1] == '-') {
		ping_ctx->opt = TTL;
		if (strncmp(option + 2, "ttl=", 4) == 0) {
			
			if (strlen(option) == 6) {
				fprintf(stderr, "ft_ping: option value too small:\n");
				return ;
			}
			char *ptr = option + 6;
			while (*ptr) {
				if (!isdigit(*ptr)) {
					strcpy(buf, option + 6);
					return ;
				}
				ptr++;
			}
			long long nb = atoll(option + 6);
			if (nb > 255)
				fprintf(stderr, "ft_ping: option value too big: %lld\n", nb);
			else if (nb == 0)
				fprintf(stderr, "ft_ping: option value too small: %lld\n", nb);
			else if (nb < 0)
				fprintf(stderr, "ft_ping: option value too big: %lld\n", nb);
			strcpy(buf, option + 6);
			return ;
		} 
		if (strcmp(option + 2, "ttl") == 0)
			strcpy(buf, "ttl");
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
	if (s != 0) {
		return (0);
	}
	struct sockaddr_in *addr = (struct sockaddr_in *)res->ai_addr;
	ping_ctx->dest_ip = addr->sin_addr.s_addr;
	ping_ctx->target_addr = *addr;
	ping_ctx->target_hostname = strdup(arg);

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

	int i = 0;
	while (tmp[i]) {
		if (!tmp[i] || tmp[i][0] == '\0') {
			fprintf(stderr, "ft_ping: unknown host\n");
			free(opt);
			return (1);
		}
		if (tmp[i][0] == '-') {
			memset(opt, 0, 1024);
			get_option(tmp[i], ping_ctx, opt);
			if (opt[0] == '\0') {
				free(opt);				
				return (1);
			}
			else if (strcmp(opt, "-?") == 0) {
				free(opt);
				return (0);
			}
			else if (argc == 1 && strcmp(opt, "-v") == 0 && ping_ctx->verbose == 1) {
				fprintf(stderr, "ft_ping: missing host operand\n");
				fprintf(stderr, "Try 'ping --help' or 'ping --usage' for more information.\n");
 				free(opt);
				return (127);
			} else if (ping_ctx->opt == TTL && strcmp(opt, "ttl") == 0) {
				if (argc == 1) {
					fprintf(stderr, "ft_ping: option '--ttl' requires an argument\n");
					fprintf(stderr, "Try 'ping --help' or 'ping --usage' for more information.\n");
					free(opt);
					return (64);
				}
				if (tmp[i + 1]) {
					i++;
					if (tmp[i][0] == '\0') {
						fprintf(stderr, "ft_ping: option value too small: \n");
						free(opt);
						return (1);
					}
					char *ptr = tmp[i];
					while (*ptr) {
						if (!isdigit(*ptr)) {
							fprintf(stderr, "ft_ping: invalid value ");
							fprintf(stderr, "(`%s' near `%s')\n", tmp[i], tmp[i]);
							free(opt);
							return (1);
						}
						ptr++;
					}
					ptr = NULL;
					long long nb = atoll(tmp[i]);
					if (nb > 255) {
						fprintf(stderr, "ft_ping: option value too big: %lld\n", nb);
						free(opt);
						return (1);
					} else if (nb == 0) {
						fprintf(stderr, "ft_ping: option value too small: %lld\n", nb);
						free(opt);
						return (1);
					}
					else if (nb < 0) {
						fprintf(stderr, "ft_ping: option value too big: %lld\n", nb);
						free(opt);
						return (1);
					} else {
						ping_ctx->send_ttl = nb;
					}
				}
			}
			else if (ping_ctx->opt == TTL && strcmp(opt, &(tmp[i][6])) == 0) {
				long long nb = atoll(opt);
				ping_ctx->send_ttl = nb;
			}
			else if (strcmp(opt, "-v") != 0 ) {
				free(opt);
				return (64);
			}
		} else {
			if (contain_space_char(tmp[i])) {
				fprintf(stderr, "ft_ping: unknown host\n");
				free(opt);
				return (1);
			}
			if (!get_hostname(tmp[i], ping_ctx)) {
				fprintf(stderr, "ft_ping: unknown host\n");
				free(opt);
				return (1);
			}
			if (ping_ctx->opt == TTL && invalid_ttl == 1) {
				fprintf(stderr, "ft_ping: invalid value ");
				fprintf(stderr, "(`%s' near `%s')\n", ping_ctx->target_hostname, ping_ctx->target_hostname);
				free(opt);
				return (1);
			}
		}
		i++;
	}
	if (!tmp[i] && !ping_ctx->target_hostname) {
		fprintf(stderr, "ft_ping: missing host operand\n");
		fprintf(stderr, "Try 'ping --help' or 'ping --usage' for more information.\n");
		free(opt);
		return (127);
	}
	free(opt);
	tmp = NULL;
	return (0);
}

int	parse_ping_recv(char *recvbuf, t_ping_ctx *ping_ctx, t_icmp_packet *recv_packet, ssize_t n) {
	struct iphdr *ip;
	int ip_len = 0;
	struct iphdr *inner_ip;
	int inner_len = 0;
	t_icmphdr inner_icmp;

	if (n < (ssize_t)sizeof(struct iphdr))
		return 0;
	ip = (struct iphdr *)recvbuf;
	ip_len = ip->ihl * 4;
	if (ip_len < 20 || n < (ip_len + (ssize_t)sizeof(t_icmphdr)))
		return 0;
	ping_ctx->source_ip = ip->saddr;
	inet_ntop(AF_INET, &(ip->saddr), ping_ctx->ip_str, sizeof(ping_ctx->ip_str));
	ping_ctx->recv_ttl = ip->ttl;
	ping_ctx->recv_len = n - ip_len;

	size_t cp = n - ip_len;
	if (cp > sizeof(*recv_packet))
		cp = sizeof(*recv_packet);
	memset(recv_packet, 0, sizeof(t_icmp_packet));
	memcpy(recv_packet, recvbuf + ip_len, cp);

	if (recv_packet->hdr.type == TIME_EXCEEDED
		|| recv_packet->hdr.type == DESTINATION_UNREACHABLE) {
		if (n < ip_len + 8 +(ssize_t)sizeof(struct iphdr))
			return 0;
		inner_ip = (struct iphdr *)(recvbuf + ip_len + 8);
		inner_len = inner_ip->ihl * 4;
		if (inner_len < 20 || inner_ip->protocol != IPPROTO_ICMP || n < (ip_len + 8 + inner_len + 8))
			return 0;
		memcpy(&inner_icmp, recvbuf + ip_len + 8 + inner_len, 8);
		recv_packet->hdr.id = inner_icmp.id;
		recv_packet->hdr.sequence = inner_icmp.sequence;
	} else if (recv_packet->hdr.type != ECHO_REPLY)
		return 0;
	recv_packet->hdr.id = ntohs(recv_packet->hdr.id);
	recv_packet->hdr.sequence = ntohs(recv_packet->hdr.sequence);
	return 1;
}

int	is_my_reply(t_icmp_packet recv_packet, int seq) {
	if (recv_packet.hdr.id != (getpid() & 0xFFFF))
		return 0;
	if (recv_packet.hdr.type == TIME_EXCEEDED
		|| recv_packet.hdr.type == DESTINATION_UNREACHABLE)
		return 1;
	return (recv_packet.hdr.id == (getpid() & 0xFFFF) &&  recv_packet.hdr.sequence == seq);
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