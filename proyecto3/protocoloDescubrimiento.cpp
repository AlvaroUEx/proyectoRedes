#include "protocoloDescubrimiento.h"

unsigned char * tramaDescubrimiento(unsigned char *mac_src, unsigned char *mac_dst, unsigned char *type){

    return BuildHeader(mac_src, mac_dst, type);
}

unsigned char * tramaRespuesta(unsigned char *mac_src, unsigned char *mac_dst, unsigned char *type){
    return BuildHeader(mac_src, mac_dst, type);
}