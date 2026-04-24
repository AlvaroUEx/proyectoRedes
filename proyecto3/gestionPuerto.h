#include <stdio.h>
#include <iostream>
#include "linkLayer.h"
#ifndef _GESTIONPUERTO_H
#define _GESTIONPUERTO_H
using namespace std; 

void EnviarCaracter(interface_t iface, char dato, unsigned char *mac_src, unsigned char *mac_dst, unsigned char *type);

char RecibirCaracter(interface_t iface);

void ModoInteractivo(interface_t iface, unsigned char * mac_src, unsigned char * mac_dst, unsigned char * type);

void EnviarFichero(interface_t iface, unsigned char *mac_src, unsigned char *mac_dst, unsigned char *type);

int RecibirFichero(interface_t iface, unsigned char * type);

void EnviarFicheroPotoc(interface_t iface, unsigned char *mac_src, unsigned char *mac_dst, unsigned char *protocol);

void RecibirFicheroProtoc(interface_t iface, unsigned char *mac_src, unsigned char *mac_dst, unsigned char *protocol);

unsigned char CalcularBCE(unsigned char *datos, int longuitud);

#endif
