#include <stdio.h>
#include <iostream>
#include "linkLayer.h"
#ifndef _PROTOCOLODESCUBRIMIENTO_H
#define _PROTOCOLODESCUBRIMIENTO_H
using namespace std; 

unsigned char * tramaDescubrimiento(unsigned char *mac_src, unsigned char *mac_dst, unsigned char *type);

unsigned char * tramaRespuesta(unsigned char * mac_src, unsigned char * mac_dst, unsigned char *type);

#endif