#include "gestionPuerto.h"

static void MostrarTramaControl(char tipo, unsigned char control, unsigned char numTrama){
    const char *descripcion= "";

    if(control == 0x05){
        descripcion= "ENQ";
    }
    else if(control == 0x04){
        descripcion= "EOT";
    }
    else if(control == 0x06){
        descripcion= "ACK";
    }
    else if(control == 0x21){
        descripcion= "NACK";
    }
    else if(control == 0x02){
        descripcion= "STX";
    }

    printf("%c R %s %c\n", tipo, descripcion, numTrama);
}

static void MostrarTramaDatosMaestra(unsigned char numTrama, unsigned char bce){
    printf("E R STX %c %d\n", numTrama, (int)bce);
}

static void MostrarTramaDatosEsclava(unsigned char numTrama, unsigned char bceRecibido, unsigned char bceCalculado){
    printf("R R STX %c %d %d\n", numTrama, (int)bceRecibido, (int)bceCalculado);
}

static int EsTramaControl(const apacket_t &frame, unsigned char *protocol, unsigned char control, unsigned char numTrama){
    if(frame.packet == NULL){
        return 0;
    }

    if(frame.packet[12] != protocol[0] || frame.packet[13] != protocol[1]){
        return 0;
    }

    if(frame.header.len < 17){
        return 0;
    }

    return frame.packet[14] == 'R' && frame.packet[15] == control && frame.packet[16] == numTrama;
}

static int LeerTeclaFuncion(){
    if(!kbhit()){
        return 0;
    }

    int tecla1= getch();
    if(tecla1 != 27){
        return tecla1;
    }

    if(!kbhit()){
        return 27;
    }

    int tecla2= getch();
    if(tecla2 != 'O'){
        return tecla2;
    }

    if(!kbhit()){
        return tecla2;
    }

    return getch();
}

static void LeerErroresPendientes(int *erroresPendientes){
    int tecla= LeerTeclaFuncion();
    while(tecla != 0){
        if(tecla == 'S'){
            (*erroresPendientes)++;
        }
        tecla= LeerTeclaFuncion();
    }
}

static unsigned char *ConstruirTramaControl(unsigned char *mac_src, unsigned char *mac_dst, unsigned char *protocol, unsigned char control, unsigned char numTrama){
    unsigned char payload[3];
    payload[0]= 'R';
    payload[1]= control;
    payload[2]= numTrama;

    return BuildFrame(mac_src, mac_dst, protocol, payload);
}

void EnviarCaracter(interface_t iface, char dato, unsigned char *mac_src, unsigned char *mac_dst, unsigned char *type){

    unsigned char *payload= (unsigned char*) malloc (sizeof(char));
    payload[0]= dato;

    unsigned char *frame=  BuildFrame(mac_src, mac_dst, type, payload);

    SendFrame(&iface, frame, 1);

    free(payload);
    free(frame);
}

char RecibirCaracter(interface_t iface){
    apacket_t frame= ReceiveFrame(&iface);

    const unsigned char *datos= frame.packet;

    if(datos != NULL){

        const unsigned char *payload= datos + 14;

        return payload[0];
    }
    else{
        return '0';
    }
}

void ModoInteractivo(interface_t iface, unsigned char * mac_src, unsigned char * mac_dst, unsigned char * type){

    printf("Pulse los carecteres a enviar: \n");

    char car= 0;
    while(car != 27){
      char recibido= RecibirCaracter(iface);

      if(recibido != '0'){
        printf("Recibido: %c\n", recibido);
        printf("Caracteres recibidos: 1\n");
      }

      if(kbhit()){
        car= getch();
        if(car != 27){
          EnviarCaracter(iface, car, mac_src, mac_dst, type);
        }
      }
    }
}

void EnviarFichero(interface_t iface, unsigned char *mac_src, unsigned char *mac_dst, unsigned char *type){

    FILE *file;
    unsigned char buffer[254];
    size_t leidos;
    unsigned char *frame;
    int numTrama= 1;

    file= fopen("envio.txt", "r");
    if(file == NULL){
        printf("Error al abrir el fichero envio.txt");
        return;
    }

    printf("Enviando fichero envio.txt \n");

    while((leidos = fread(buffer, 1, 254, file)) > 0){
        frame= BuildFrame(mac_src, mac_dst, type, buffer);

        if(frame != NULL){
            SendFrame(&iface, frame, (int)leidos);

            printf("Trama %d enviada. Caracteres enviados: %d\n", numTrama, (int)leidos);

            free(frame);
            numTrama++;
        }
        else{
            printf("Error al construir la trama \n");
            fclose(file);
            return;
        }
    }

    fclose(file);
    printf("Fin del envio del fichero \n");
}

int RecibirFichero(interface_t iface, unsigned char * type){

    apacket_t frame= ReceiveFrame(&iface);

    if(frame.packet != NULL && frame.packet[13] == type[1] && frame.packet[12] == type[0]){
        if(frame.header.len >= 17 && frame.packet[14] == 'R'){
            unsigned char control= frame.packet[15];
            if(control == 0x05 || control == 0x04 || control == 0x06 || control == 0x21 || control == 0x02){
                return 0;
            }
        }

        int nDatos= frame.header.len - 14;
        if(nDatos > 0){
            printf("Caracteres recibidos: %d\n", nDatos);
            printf("Recibido: ");
        }

        for(int i= 0; i < nDatos; i++){
            printf("%c", frame.packet[14 + i]);
        }

        printf("\n");
        return 1;
    }

    return 0;
}

void EnviarFicheroPotoc(interface_t iface, unsigned char *mac_src, unsigned char *mac_dst, unsigned char *protocol){
    FILE *file;
    unsigned char buffer[254];
    size_t leidos;
    unsigned char *frame;
    unsigned char bce;
    unsigned char payload[259];

    file= fopen("EProtoc.txt", "r");
    if(file == NULL){
        printf("Error al abrir el fichero EProtoc.txt");
        return;
    }

    int erroresPendientes= 0;

    frame= ConstruirTramaControl(mac_src, mac_dst, protocol, 0x05, '0');
    SendFrame(&iface, frame, 3);
    free(frame);
    MostrarTramaControl('E', 0x05, '0');

    int recibido= 0;
    while(recibido == 0){
        apacket_t frameControl= ReceiveFrame(&iface);
        LeerErroresPendientes(&erroresPendientes);

        if(EsTramaControl(frameControl, protocol, 0x06, '0')){
            MostrarTramaControl('R', 0x06, '0');
            recibido= 1;
        }
    }

    unsigned char numTrama= '0';
    while((leidos = fread(buffer, 1, 254, file)) > 0){
        bce= CalcularBCE(buffer, (int)leidos);

        payload[0]= 'R';
        payload[1]= 0x02;
        payload[2]= numTrama;
        payload[3]= (unsigned char)leidos;

        for(int i= 0; i < (int)leidos; i++){
            payload[4 + i]= buffer[i];
        }
        payload[4 + leidos]= bce;

        int confirmado= 0;
        int primerEnvio= 1;
        while(!confirmado){
            frame= BuildFrame(mac_src, mac_dst, protocol, payload);

            if(primerEnvio && erroresPendientes > 0){
                printf("INTRODUCIENDO ERROR\n");
                frame[18]= 135;
                erroresPendientes--;
            }

            SendFrame(&iface, frame, 5 + (int)leidos);
            free(frame);
            MostrarTramaDatosMaestra(numTrama, bce);

            int respuestaRecibida= 0;
            while(!respuestaRecibida){
                apacket_t frameAnswer= ReceiveFrame(&iface);
                LeerErroresPendientes(&erroresPendientes);

                if(EsTramaControl(frameAnswer, protocol, 0x06, numTrama)){
                    MostrarTramaControl('R', 0x06, numTrama);
                    confirmado= 1;
                    respuestaRecibida= 1;
                }
                else if(EsTramaControl(frameAnswer, protocol, 0x21, numTrama)){
                    MostrarTramaControl('R', 0x21, numTrama);
                    respuestaRecibida= 1;
                }
            }

            primerEnvio= 0;
        }

        numTrama= (numTrama == '0') ? '1' : '0';
    }

    fclose(file);

    frame= ConstruirTramaControl(mac_src, mac_dst, protocol, 0x04, '0');
    SendFrame(&iface, frame, 3);
    free(frame);
    MostrarTramaControl('E', 0x04, '0');

    recibido= 0;
    while(recibido == 0){
        apacket_t frameControl= ReceiveFrame(&iface);
        LeerErroresPendientes(&erroresPendientes);

        if(EsTramaControl(frameControl, protocol, 0x06, '0')){
            MostrarTramaControl('R', 0x06, '0');
            recibido= 1;
        }
    }
}

void RecibirFicheroProtoc(interface_t iface, unsigned char *mac_src, unsigned char *mac_dst, unsigned char *protocol){
    FILE *file= fopen("RProtoc.txt", "wb");
    if(file == NULL){
        printf("Error al abrir el fichero RProtoc.txt");
        return;
    }

    int establecido= 0;
    while(!establecido){
        apacket_t frameRecibida= ReceiveFrame(&iface);

        if(EsTramaControl(frameRecibida, protocol, 0x05, '0')){
            MostrarTramaControl('R', 0x05, '0');

            unsigned char *ack= ConstruirTramaControl(mac_src, mac_dst, protocol, 0x06, '0');
            SendFrame(&iface, ack, 3);
            free(ack);
            MostrarTramaControl('E', 0x06, '0');
            establecido= 1;
        }
    }

    unsigned char numEsperado= '0';
    int finalizar= 0;
    while(!finalizar){
        apacket_t frameRecibida= ReceiveFrame(&iface);

        if(frameRecibida.packet == NULL){
            continue;
        }

        if(frameRecibida.packet[12] != protocol[0] || frameRecibida.packet[13] != protocol[1]){
            continue;
        }

        if(frameRecibida.header.len < 17){
            continue;
        }

        if(frameRecibida.packet[14] != 'R'){
            continue;
        }

        unsigned char control= frameRecibida.packet[15];
        unsigned char numTrama= frameRecibida.packet[16];

        if(control == 0x02){
            if(frameRecibida.header.len < 19){
                continue;
            }

            int longitud= frameRecibida.packet[17];
            if(frameRecibida.header.len < 19 + longitud){
                continue;
            }

            unsigned char *datos= frameRecibida.packet + 18;
            unsigned char bceRecibido= frameRecibida.packet[18 + longitud];
            unsigned char bceCalculado= CalcularBCE(datos, longitud);

            MostrarTramaDatosEsclava(numTrama, bceRecibido, bceCalculado);

            if(bceRecibido != bceCalculado){
                unsigned char *nack= ConstruirTramaControl(mac_src, mac_dst, protocol, 0x21, numTrama);
                SendFrame(&iface, nack, 3);
                free(nack);
                MostrarTramaControl('E', 0x21, numTrama);
            }
            else{
                if(numTrama == numEsperado){
                    fwrite(datos, 1, longitud, file);
                    numEsperado= (numEsperado == '0') ? '1' : '0';
                }

                unsigned char *ack= ConstruirTramaControl(mac_src, mac_dst, protocol, 0x06, numTrama);
                SendFrame(&iface, ack, 3);
                free(ack);
                MostrarTramaControl('E', 0x06, numTrama);
            }
        }
        else if(control == 0x04 && numTrama == '0'){
            MostrarTramaControl('R', 0x04, '0');

            unsigned char *ack= ConstruirTramaControl(mac_src, mac_dst, protocol, 0x06, '0');
            SendFrame(&iface, ack, 3);
            free(ack);
            MostrarTramaControl('E', 0x06, '0');
            finalizar= 1;
        }
    }

    fclose(file);
}

unsigned char CalcularBCE(unsigned char *datos, int longuitud){
    if(longuitud <= 0){
        return 1;
    }

    unsigned char bce= datos[0];
    for(int i= 1; i < longuitud; i++){
        bce ^= datos[i];
    }

    if(bce == 0 || bce == 255){
        bce= 1;
    }

    return bce;
}
