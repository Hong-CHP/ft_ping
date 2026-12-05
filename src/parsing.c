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

char	get_option(char *option, t_ping_ctx *ping_ctx) {
		if (!option[1]) {
			ping_ctx->opt = INVALID;
			fprintf(stderr, "ft_ping: unknown host\n");
			return '\0';
		}
		if (option[1] == '?') {
			// print_usage();
			printf("print usage\n");
			ping_ctx->opt = HELP;
			return '?';
		} else if (option[1] == 'v') {
			ping_ctx->opt = VERBOSE;
			int i = 2;
			while (option[i]) {			
				if (option[i] == '?') {
					// print_usage();
					printf("print usage\n");
					ping_ctx->opt = HELP;
					return '?';
				} else if (option[i] != 'v') {
					ping_ctx->opt = INVALID;
					fprintf(stderr, "ft_ping: invalid option --'%c'\n", option[i]);
					fprintf(stderr, "Try 'ping --help' or 'ping --usage' for more information.\n");
					return option[i];
				}
				i++;
			}
			return 'v';
		} else {
			ping_ctx->opt = INVALID;
			fprintf(stderr, "ft_ping: invalid option --'%c'\n", option[1]);
			fprintf(stderr, "Try 'ping --help' or 'ping --usage' for more information.\n");
			return option[1];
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
		fprintf(stderr, "ft_ping: getaddrinfo: %s", gai_strerror(s));
		return (0);
	}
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

	ping_ctx->opt = NO_OPT;
	while (*tmp) {
		if (!*tmp || *tmp[0] == '\0') {
			fprintf(stderr, "ft_ping: unknown host\n");
			return (1);
		}
		if ((*tmp)[0] == '-') {
			char c = get_option(*tmp, ping_ctx);
			if (c == '\0')
				return (1);
			else if (c == '?')
				return (0);
			else if (argc == 1 && c == 'v' && ping_ctx->opt == VERBOSE) {
				fprintf(stderr, "ft_ping: missing host operand\n");
				fprintf(stderr, "Try 'ping --help' or 'ping --usage' for more information.\n");
 				return (127);
			}
			else if (c != 'v')
				return (64);
		} else {
			if (contain_space_char(*tmp)) {
				fprintf(stderr, "ft_ping: unknown host\n");
				return(1);
			}
			get_hostname(*tmp, ping_ctx);
		}
		tmp++;
	}
	tmp = NULL;
	return (0);
}

void	parse_ping_recv(char *recvbuf, t_ping_ctx *ping_ctx, t_icmp_packet *recv_packet, t_icmp_packet sent_packet) {
	struct iphdr *ip;
	

	(void)sent_packet;

	ip = (struct iphdr *)recvbuf;
	ping_ctx->recv_ttl = ip->ttl;
	recv_packet = (t_icmp_packet *)(recvbuf + ip->ihl * 4);
	recv_packet->hdr.sequence = ntohs(recv_packet->hdr.sequence);
	if (recv_packet->hdr.type == ECHO_REPLY) {
		if (ntohs(recv_packet->hdr.id) != (getpid() & 0xFFFF))
			return ;	
		print_reply(ping_ctx, recv_packet);
		// printf("Reply\n");
	} else if (recv_packet->hdr.type == DESTINATION_UNREACHABLE) {
		// print_unreachable();
		printf("Unreachable\n");
	} else if (recv_packet->hdr.type == TIME_EXCEEDED) {
		// print_exceeded();
		printf("Exceeded\n");
	} else {
		printf("Invalid\n");
		// print_invalid();
	}
}