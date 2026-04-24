//============================================================================
// ----------- PRACTICAS DE FUNDAMENTOS DE REDES DE COMUNICACIONES -----------
// ---------------------------- CURSO 2025/26 --------------------------------
// ----------------------------- SESION2.CPP ---------------------------------
//============================================================================
#include <stdio.h>
#include <stdio_ext.h>
#include <iostream>
#include "linkLayer.h"
#include "gestionPuerto.h"
#include "protocoloDescubrimiento.h"


using namespace std;

int main(){

    unsigned char mac_dst[6]={0x00, 0x00, 0x00, 0x00,0x00, 0x00};
    unsigned char broadcast[6]={0xFF, 0xFF, 0xFF, 0xFF,0xFF, 0xFF};

    printf("\n----------------------------\n");
    printf("------ SESION 4 - FRC ------\n");
    printf("----------------------------\n");

    interface_t iface;
    pcap_if_t *avail_ifaces=NULL;

    avail_ifaces=GetAvailAdapters();
    int i= 0;
    pcap_if_t *it= avail_ifaces;
    while(it != nullptr){
      printf("[%d] %s\n", i, it->name);
      i++;
      it= it->next;
    }

    int elegida;
    cout<<"Seleccione una Interfaz: ";
    cin>>elegida;

    if(elegida < 0 || elegida > i){
      cout<<"NO es posible esa opcion";
    }

    int j= 0;
    pcap_if_t *ite= avail_ifaces;
    pcap_if_t *nameSource= nullptr;
    while(ite != nullptr){
      if(elegida == j){
        cout<<"Interfaz elegida: "<<ite->name<<endl;
        nameSource= ite;
      }
      j++;
      ite= ite->next;
    }

    setDeviceName(&iface, (char *)nameSource->name);
    GetMACAdapter(&iface);

    printf("La MAC origen es: %02X:%02X:%02X:%02X:%02X:%02X\n",
       iface.MACaddr[0],
       iface.MACaddr[1],
       iface.MACaddr[2],
       iface.MACaddr[3],
       iface.MACaddr[4],
       iface.MACaddr[5]);

    int numeroGrupo;

    printf("Introduzca el nÃºmero de grupo: \n");
    cin>>numeroGrupo;

    int Puerto=OpenAdapter(&iface);

    if(Puerto != 0)
      {
          printf("Error al abrir el puerto\n");
          getch();
          return (1);
      }
    else
      printf("Puerto abierto correctamente\n");

    __fpurge(stdin);

    unsigned char typeDescubrimiento[2];
    typeDescubrimiento[0]= numeroGrupo + 48;
    typeDescubrimiento[1]= 0x01;

    unsigned char typeRespuesta[2];
    typeRespuesta[0]= numeroGrupo +48;
    typeRespuesta[1]= 0x02;

    unsigned char type[2];
    type[0]= numeroGrupo + 48;
    type[1]= 0x00;

    int modoElegido;
    printf("Seleccion el modo de la estacion: \n");
    printf("    [1] Modo Maestra\n");
    printf("    [2] Modo Esclava\n");
    cin>>modoElegido;

    int maestro= 0;
    int worker= 0;
    int estacionEncontrada= 0;
    switch (modoElegido)
    {
      case 1: {
        maestro= 1;
        unsigned char *tramaMaster;
        tramaMaster= tramaDescubrimiento(iface.MACaddr, broadcast, typeDescubrimiento);
        SendFrame(&iface, tramaMaster, 0);
        free(tramaMaster);
        printf("Esperando que se una la estaciÃ³n esclava\n");

        int encontrado= 0;
        apacket_t tramaRespuestaWorker;
        while(encontrado == 0){
          tramaRespuestaWorker= ReceiveFrame(&iface);

          if(tramaRespuestaWorker.packet != NULL && tramaRespuestaWorker.packet[12] == typeRespuesta[0] && tramaRespuestaWorker.packet[13] == typeRespuesta[1]){
            encontrado= 1;
          }
        }

        for(int k= 0; k < 6; k++){
          mac_dst[k]= tramaRespuestaWorker.packet[6 + k];
        }

        printf("EstaciÃ³n encontrada. La MAC es: %02X:%02X:%02X:%02X:%02X:%02X\n",
                mac_dst[0],
                mac_dst[1],
                mac_dst[2],
                mac_dst[3],
                mac_dst[4],
                mac_dst[5]);

        estacionEncontrada= 1;
        break;
      }
      case 2: {
        worker= 1;
        int recibido= 0;
        apacket_t tramaRecibida;
        while(!recibido){
          tramaRecibida= ReceiveFrame(&iface);

          if(tramaRecibida.packet != NULL){
            recibido= 1;
          }
        }

        for(int k= 0; k < 6; k++){
          mac_dst[k]= tramaRecibida.packet[6 + k];
        }

        unsigned char *tramaWorker;
        tramaWorker= tramaRespuesta(iface.MACaddr, mac_dst, typeRespuesta);
        SendFrame(&iface, tramaWorker, 0);
        free(tramaWorker);

        estacionEncontrada= 1;
        break;
      }
      default:
        break;
    }

    if(estacionEncontrada){
      if(maestro){
        printf("Seleccione modo: \n");
        printf("[F1] - EnvÃ­o de caracteres interactico\n");
        printf("[F2] - EnvÃ­o de un fichero\n");
        printf("[F3] - Protocolo de paro y espera\n");
        printf("[F4] - Introducir error en el protocolo\n");
        printf("[ESC] - Salir\n");
      }
      else{
        printf("Seleccione opciÃ³n:\n");
        printf("[F1] - EnvÃ­o de caracteres interactico\n");
        printf("[F3] - Protocolo de paro y espera\n");
        printf("[ESC] - Salir\n");
      }

      int salir= 0;

      while(!salir){
        if(!maestro){
          RecibirFichero(iface, type);
        }

        if(kbhit()){

          int tecla1= getch();
          if(tecla1 == 27){
            if(!kbhit()){
              salir= 1;
            }
            else{
              int tecla2= getch();
              if(tecla2 == 'O'){
                int tecla3= getch();
                if(tecla3 == 'P'){
                  printf("Modo intereactivo\n");
                  ModoInteractivo(iface, iface.MACaddr, mac_dst, type);
                }
                else if(tecla3 == 'Q'){
                  if(maestro){
                    printf("EnvÃ­o de fichero\n");
                    EnviarFichero(iface, iface.MACaddr, mac_dst, type);
                  }
                }
                else if(tecla3 == 'R'){
                  printf("Protocolo de paro y espera\n");
                  if(maestro){
                    EnviarFicheroPotoc(iface, iface.MACaddr, mac_dst, type);
                  }
                  else if(worker){
                    RecibirFicheroProtoc(iface, iface.MACaddr, mac_dst, type);
                  }
                }
                else if(tecla3 == 'S'){
                  if(maestro){
                    printf("Pulse F4 durante el protocolo para introducir error en la siguiente trama\n");
                  }
                }
              }
            }
          }
        }
      }
    }

    CloseAdapter(&iface);
    printf("Puerto cerrado\n");

  return 0;
}
