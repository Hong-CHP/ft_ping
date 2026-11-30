#include "ft_ping.h"

uint16_t    icmp_checksum(void *packet, size_t size) {
    uint16_t *ptr = packet;
    uint32_t sum = 0;

    while (size > 1) {
        sum += *ptr++;
        size -= 2;
    }

    if (size)
        sum += (uint8_t)*ptr++;

    while (sum >> 16) {
        sum = (sum & 0XFFFF) + (sum >> 16);
    }
    return ~sum;
}

void    fill_payload(t_icmp_packet *packet) {
    memset(packet->payload, 0, izeof(packet->payload));
    struct timeval tv;
    gettimeofday(&tv, NULL);
    memcpy(packet->payload, &tv, sizeof(tv));
    size_t payload_len = strlen(packet->payload);
    if (payload_len < 56) {
        while (payload_len != 56)
            packet->payload[payload_len++] = 'a';
    }
}

void    build_icmp_packet(t_icmp_packet *packet, int seq) {
    (packet->hdr).type = ECHO_REQUEST;
    (packet->hdr).code = 8;
    (packet->hdr).checksum = 0;
    (packet->hdr).id = htons(getpid());
    (packet->hdr).sequence = htons(seq);
       
    fill_payload(packet);

    (packet->hdr).checksum = icmp_checksum(&packet, sizeof(packet));
}