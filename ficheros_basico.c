#include "ficheros_basico.h"



/* ----------------------------------------
                 NIVEL 2
---------------------------------------- */

/**
 * Calcula el tamaño en bloques necesario para el mapa de bits (MB).
 *
 * Cada bit del mapa de bits representa un bloque, y los bits se agrupan en bytes (8bits==1byte),
 * mientras que los bytes se agrupan en bloques de tamaño BLOCKSIZE. Esta función calcula cuántos
 * bloques son necesarios para almacenar el mapa de bits, considerando si hay bytes restantes que
 * requieran un bloque adicional.
 *
 * @param nbloques Número total de bloques del sistema.
 * @return El número de bloques necesarios para almacenar el mapa de bits.
 */
int tamMB(unsigned int nbloques){ 
    unsigned int bytes = (nbloques / 8);
    unsigned int bloques = bytes / BLOCKSIZE; 

    if (bytes % BLOCKSIZE != 0){ // Añadimos un bloque adicional si hay bytes restantes
        bloques++;
    }

    return bloques;
}

/**
 * Calcula el tamaño en bloques necesario para el Array de Inodos (AI).
 *
 * Dado un número total de inodos (ninodos), esta función calcula cuántos bloques
 * son necesarios para almacenar el array de inodos. Cada inodo ocupa un tamaño fijo
 * (INODOSIZE), y los bloques tienen un tamaño fijo (BLOCKSIZE). Si el número de
 * inodos no encaja exactamente en un número entero de bloques, se añade un bloque
 * adicional para almacenar el resto.
 *
 * @param ninodos Número total de inodos del sistema.
 * @return El número de bloques necesarios para almacenar el array de inodos.
 */
int tamAI(unsigned int ninodos){ 
    unsigned int inodos = ninodos;
    unsigned int bloques = inodos / (BLOCKSIZE / INODOSIZE); // Calculamos la cantidad de bloques necesarios para los inodos

    if (inodos % (BLOCKSIZE / INODOSIZE) != 0){ // Añadimos un bloque adicional si hay inodos restantes
        bloques++;
    }

    return bloques;
}

/**
 * Inicializa el superbloque del sistema de ficheros.
 *
 * Esta función configura los campos de la estructura SB (SuperBloque) con las posiciones
 * de los bloques del mapa de bits, array de inodos, y bloques de datos, así como las
 * cantidades iniciales de bloques e inodos libres. Finalmente, escribe la estructura
 * en el bloque correspondiente mediante bwrite()
 *
 * @param nbloques Número total de bloques del sistema.
 * @param ninodos Número total de inodos del sistema.
 * 
 * @return 
 * EXITO (0) si nada ha fallado.
 * FALLO (-1) en caso de error.
 */
int initSB(unsigned int nbloques, unsigned int ninodos){ 
    struct superbloque SB;

    SB.posPrimerBloqueMB = posSB + tamSB;
    SB.posUltimoBloqueMB = SB.posPrimerBloqueMB + tamMB(nbloques) - 1;
    SB.posPrimerBloqueAI = SB.posUltimoBloqueMB + 1;
    SB.posUltimoBloqueAI = SB.posPrimerBloqueAI + tamAI(ninodos) - 1;
    SB.posPrimerBloqueDatos = SB.posUltimoBloqueAI + 1;
    SB.posUltimoBloqueDatos = nbloques - 1;
    SB.posInodoRaiz = 0;
    SB.posPrimerInodoLibre = 0;
    SB.cantBloquesLibres = nbloques;
    SB.cantInodosLibres = ninodos;
    SB.totBloques = nbloques;
    SB.totInodos = ninodos;
    
    if (bwrite(posSB, &SB) == FALLO){ // Escribimos la estructura en el bloque posSB
        fprintf(stderr, RED "ficheros_basico.c: Error al escribir el superbloque en el bloque %d en initSB()\n" RESET, posSB);
        return FALLO;
    }

    return EXITO;
}


/**
 * Calcula la potencia de una base elevada a un exponente.
 * 
 * Función helper ya que para usar la librería de Math.h aparentemente hay que 
 * modificar sustancialmente el Makefile (uso de -lm para hacer el vínculo)
 *
 * @param base El número base que se elevará a la potencia de exp.
 * @param exp El exponente al que se eleva la base. Debe ser no negativo.
 * @return El resultado de base^exp si exp >= 0, o -1 si exp < 0.
 */
int my_pow(int base, int exp){
    if (exp < 0) { //Exponentes negativos no se consideran válidos
        return -1; 
    }

    int result = 1;
    while (exp){
        if (exp & 1){
            result *= base;
        }
        exp >>= 1;
        base *= base;
    }

    return result;
}


/*
Este metodo se encarga de inicializar el mapa de bits del sistema de ficheros.
Superbloque, bitmap y tabla de inodos están ocupados al principio.
1. Lee el superbloque para saber cuántos cuantos bloques ocupan los metadatos.
2. Crea un buffer de memoria (tamaño BLOCKSIZE) y rellena el buffer con 1 a los sitios ocupados (metadatos). 
3. Escribe el buffer en el primer bloque del mapa de bits (SB.posPrimerBloqueMB) y actualiza el superbloque.

 *
 * @param
 * 
 * @return 
 * EXITO (0) si la inicialización se realiza correctamente.
 * FALLO (-1) si ocurre algún error al leer/escribir en el dispositivo.
 */
int initMB(){ 
    struct superbloque SB;

    if (bread(posSB, &SB) == FALLO){
        fprintf(stderr, "ficheros_basico.c: Error al leer el superbloque en initMB()\n");
        return FALLO;
    }
    int metadatos = (tamSB + tamMB(SB.totBloques) + tamAI(SB.totInodos));

   // Creamos un buffer de memoria para almacenar el mapa de bits
    unsigned char bufferMB[BLOCKSIZE];
    if (memset(bufferMB, 0, BLOCKSIZE) == NULL){
        return FALLO;
    }
    // int bloquesocupados= (metadatos/8)/1024;
    int bytesa1 = metadatos / 8;

    int resto = metadatos % 8;
    int numBloqueAdicional = 0;
    int x = 0;
    
    // rellenamos el buffer con tantos unos como la variable bytesa1
    for (; x <= (bytesa1 - 1); x++){
        bufferMB[x] = 255;
    }
// calculo de bloque restante
   // If resto = 3, numBloqueAdicional = 2^7 + 2^6 + 2^5 = 224 (binary: 11100000).
    if (resto != 0){     // calculo de bloque restante
        for (int i = 0; i < resto; i++) {
            numBloqueAdicional += my_pow(2, (8 - (i + 1)));
        }
    }
 
    bufferMB[x] = numBloqueAdicional;

    if (bwrite(SB.posPrimerBloqueMB, bufferMB) == FALLO) {     // rellenamos el resto
        printf("ERROR AL ESCRIBIR EL PRIMER BLOQUE MB");
    }
    SB.cantBloquesLibres = SB.cantBloquesLibres - metadatos;
   
    if (bwrite(posSB, &SB) == FALLO){ 
        fprintf(stderr, "Error al escribir el superbloque en el bloque %d\n", posSB);
        return FALLO;
    }

    return EXITO;
}

/**
 * Inicializa la lista de inodos libres en el sistema de ficheros.
 *
 * Esta función enlaza todos los inodos libres utilizando el campo punterosDirectos[0]
 * de cada inodo para apuntar al siguiente inodo libre. El último inodo libre apunta a 
 * UINT_MAX para indicar el final de la lista. Los inodos se inicializan como libres 
 * (tipo 'l') y se escriben en bloques en el dispositivo virtual (disco).
 *
 * Pasos principales:
 * 1. Leer el superbloque para obtener la localización del array de inodos.
 * 2. Iterar sobre cada bloque del array de inodos y cada inodo dentro de esos bloques.
 * 3. Enlazar los inodos libres entre sí utilizando punterosDirectos[0].
 * 4. Escribir los bloques de inodos actualizados en el dispositivo virtual.
 *
 * @param
 * 
 * @return 
 * EXITO (0) si la inicialización se realiza correctamente.
 * FALLO (-1) si ocurre algún error al leer/escribir en el dispositivo.
 */
int initAI(){ 
    struct superbloque SB;
    
    if (bread(posSB, &SB) == FALLO){ // Leer el superbloque para obtener la localización del array de inodos
        fprintf(stderr, RED "ficheros_basico.c: Error al leer el superbloque en initAI()\n" RESET);
        return FALLO;
    }

    unsigned int contInodos = SB.posPrimerInodoLibre + 1; //si hemos inicializado SB.posPrimerInodoLibre = 0
    struct inodo inodos[BLOCKSIZE / INODOSIZE]; // Buffer para los inodos

    // Dado que inicializamos el sistema de fichero, se asume que todos los inodos están libres y se va a 
    // sobreescribir el contenido previo. Por lo tanto la lectura previa de cada bloque de inodos "i"
    // es inecesario ya que estamos creando un bloque de inodos desde cero.++ 
    for (unsigned int i = SB.posPrimerBloqueAI; i <= SB.posUltimoBloqueAI; i++){ //para cada bloque del AI
        for (unsigned int j = 0; j < BLOCKSIZE / INODOSIZE; j++){ //para cada inodo del bloque
            inodos[j].tipo = 'l'; // libre
            if (contInodos < SB.totInodos) { //si no hemos llegado al último inodo del AI
                inodos[j].punterosDirectos[0] = contInodos; //enlazamos con el siguiente
                contInodos++;
            }
            else { // hemos llegado al último inodo
                inodos[j].punterosDirectos[0] = UINT_MAX;
                break; //hay que salir del bucle, el último bloque no tiene por qué estar completo !!!
            }
        }

        // Escribir el bloque de inodos en el dispositivo virtual
        if (bwrite(i, inodos) == FALLO) {
            fprintf(stderr, RED "ficheros_basico.c: Error al escribir el bloque de inodos %d en initAI()\n" RESET, i);
            return FALLO;
        }
    }

    return EXITO;
}

/* ----------------------------------------
                NIVEL 3
---------------------------------------- */

/**
Esta función escribe el valor indicado por el parámetro bit: 0 (libre) ó 1 (ocupado) en un determinado bit del MB que representa el bloque nbloque. 
La utilizaremos cada vez que necesitemos o liberar un bloque.
 *
 * @param nbloque Número del bloque físico a marcar en el MB.
 * @param bit Valor a escribir en el bit correspondiente (0 = libre, 1 = ocupado).
 * @return EXITO (0) si la operación se realiza correctamente, FALLO (-1) en caso de error.
 */
int escribir_bit(unsigned int nbloque, unsigned int bit) { 
//1. Leer el superbloque para saber dónde empieza los bloques de Mapa de Bits.
    struct superbloque sb;
    if (bread(posSB, &sb) == -1){
        fprintf(stderr, RED "Error en ficheros_basico.c escribir_bit() --> %d: %s\n" RESET, errno, strerror(errno));
        return -1;
    }
    //2. Calcular la posición del byte y el bit y el bloque del MB, y la posición absoluta del bloque del MB. Volcar el contenido
    // de ese bloque en un bufferMB.
    char bufferMB[BLOCKSIZE];
    int posbyte = nbloque / 8;
    int nbloqueMB = posbyte / BLOCKSIZE;
    int posbit = nbloque % 8;

    int nbloqueAbs = nbloqueMB + sb.posPrimerBloqueMB;
    if (bread(nbloqueAbs, bufferMB) == -1){
        fprintf(stderr, RED "Error en ficheros_basico.c escribir_bit() --> %d: %s\n" RESET, errno, strerror(errno));
        return -1;
    }
   //3. Saber la posición relativa del byte en el bloque del MB (posbyte) 
   // y mover la mascara a la derecha para obtener el bit que queremos escribir.
    posbyte = posbyte % BLOCKSIZE;
    unsigned char mascara = 128; // 10000000
    mascara >>= posbit;          // desplazamiento de bits a la derecha
    if (bit == 1){
        bufferMB[posbyte] |= mascara; //  operador OR para bits
    }else{
        bufferMB[posbyte] &= ~mascara; // operadores AND y NOT para bits
    }

    if (bwrite(nbloqueAbs, bufferMB) == FALLO) {
        fprintf(stderr, RED "ficheros_basico.c: Error bwrite() en escribir_bit()\n" RESET);
        return FALLO;
    }
#if DEBUGLVL3
    fprintf(stderr, GRAY "escribir_bit()-> posbyte= %d, posbit=%d,nbloqueMB=%d,nbloqueabs: %d \n" RESET, posbyte, posbit, nbloqueMB, nbloqueAbs);
#endif
    return EXITO;
}

/**
 * Lee el valor de un bit específico del mapa de bits (MB).
 *
 * Esta función se utiliza para leer el valor (0 o 1) del bit correspondiente
 * al bloque físico 'nbloque' en el mapa de bits (MB). 
 * 
 * Pasos principales:
 * 1. Leer el superbloque para obtener la localización del MB.
 * 2. Calcular la posición del byte (posbyte) y del bit (posbit) que representan el bloque 'nbloque'.
 * 3. Determinar el bloque físico absoluto (nbloqueAbs) donde se encuentra el byte.
 * 4. Leer el bloque del MB en memoria y aplicar una máscara para extraer el bit deseado.
 *
 * @param nbloque Número del bloque físico cuyo bit se desea leer.
 * @return El valor del bit leído (0 o 1) en caso de éxito, o -1 en caso de error.
 */
char leer_bit(unsigned int nbloque){ 
    struct superbloque sb;
    if (bread(posSB, &sb) == -1){
        fprintf(stderr, RED "Error en ficheros_basico.c leer_bit() --> %d: %s\n" RESET, errno, strerror(errno));
        return -1;
    }
    unsigned char mascara = 128; // 10000000

    unsigned int posbyte = nbloque / 8;
    unsigned int nbloqueMB = posbyte / BLOCKSIZE;  //esto se debe hacer DESPUÉS de posbyte :))
    posbyte = posbyte % BLOCKSIZE;
    unsigned int posbit = nbloque % 8;

    unsigned int nbloqueAbs = nbloqueMB + sb.posPrimerBloqueMB;

    unsigned char bufferMB[BLOCKSIZE];
    memset(bufferMB, '\0', BLOCKSIZE);
    if (bread(nbloqueAbs, &bufferMB) == -1){
        fprintf(stderr, RED "Error en ficheros_basico.c leer_bit() --> %d: %s\n" RESET, errno, strerror(errno));
        return -1;
    }
#if DEBUGLVL3
    fprintf(stderr, GRAY "leer_bit()-> posbyte= %d, posbit=%d,nbloqueMB=%d,nbloqueabs: %d \n" RESET, posbyte, posbit, nbloqueMB, nbloqueAbs);
#endif
    mascara >>= posbit;           // desplazamiento de bits a la derecha, los que indique posbit
    mascara &= bufferMB[posbyte]; // operador AND para bits
    mascara >>= (7 - posbit);     // desplazamiento de bits a la derecha
                                  // para dejar el 0 o 1 en el extremo derecho y leerlo en decimal

    return mascara;
}

/**
 * Reserva el primer bloque libre en el sistema de ficheros.
 *
Encuentra el primer bloque libre, consultando el MB (primer bit a 0), lo ocupa (poniendo el correspondiente bit a 1 con la ayuda de la función escribir_bit()) y devuelve su posición.
1. Leer el superbloque para saber cuántos bloques libres quedan.
2. Preparar un buffer lleno de 1s (255) para comparar con el bloque del MB.
3. El bucle itera sobre los bloques del MB, buscando un bloque que esté a 0 (libre).
   3.1 Desde primer bloque de MB hasta el último bloque de MB
   3.2 'Verifica' sirve para saber si se ha leído correctamente el bloque del MB.
   3.3 'bit' sirve para saber si el bloque está lleno de 1s (255) con memcmp.
4. Una vez encontrado el bloque de MB que contiene al menos 1 bit libre, iteramos sobre este bloque byte a byte.
   4.1 Si un byte es menor que 255, significa que hay al menos un bit libre en ese byte.
   4.2 Usamos el AND para compararlo con dicho byte y desplazamos un bit del Byte en cada iteración a la izquierda incrementando el posbit para encontrar el primer bit libre.   
   4.3 Una vez encontrado el bit libre, calculamos el número de bloque (nbloque) y lo marcamos como reservado en el MB.
   4.4 Actualizamos la cantidad de bloques libres en el superbloque y lo escribimos en el disco.
   4.5 Creamos un buffer de ceros y lo escribimos en el bloque reservado (nbloque).
5. Si no se encuentra un bloque libre, se devuelve -1.
 *
 * @param
 * 
 * @return El número del bloque reservado en caso de éxito, o -1 en caso de error.
 */
int reservar_bloque(){  
    struct superbloque SB;
    if (bread(posSB, &SB) == -1){
        fprintf(stderr, RED "Error en ficheros_basico.c reservar_bloque() --> %d: %s\n" RESET, errno, strerror(errno));
        return FALLO;
    }
    
    if (SB.cantBloquesLibres == 0){ // Si no hay bloques libres, acaba con FALLO (-1)
        fprintf(stderr, RED "Error en ficheros_basico.c reservar_bloque() --> %d: %s\nImposible reservar bloque, no quedan libres!\n" RESET, errno, strerror(errno));
        return FALLO;
    }

    unsigned int posBloqueMB = SB.posPrimerBloqueMB;
    unsigned char bufferMB[BLOCKSIZE]; // Buffer de lectura MB
    memset(bufferMB, '\0', BLOCKSIZE);
    unsigned char bufferAUX[BLOCKSIZE]; // Buffer auxiliario (todos 1)
    memset(bufferAUX, 255, BLOCKSIZE);
    int verificar = 1;
    int bit = 0;
    unsigned char mascara = 128;

    for (; posBloqueMB <= SB.posUltimoBloqueMB && verificar > 0 && bit == 0; posBloqueMB++){ // Recorremos los bloques del MB hasta encontrar uno que esté a 0
        verificar = bread(posBloqueMB, bufferMB);
        bit = memcmp(bufferMB, bufferAUX, BLOCKSIZE);
    }
    posBloqueMB--; //Una vez encontrado, retrocdecemos una posición

    if (verificar > 0){
        for (int posbyte = 0; posbyte < BLOCKSIZE; posbyte++){
            if (bufferMB[posbyte] < 255){
                int posbit = 0;
                while (bufferMB[posbyte] & mascara){
                    posbit++;
                    bufferMB[posbyte] <<= 1; // Desplazamos bits a la izquierda
                }
                // Ahora posbit contiene el bit = 0
                int nbloque = ((posBloqueMB - SB.posPrimerBloqueMB) * BLOCKSIZE + posbyte) * 8 + posbit;
                escribir_bit(nbloque, 1);                        // Marcamos el bloque como reservado
                SB.cantBloquesLibres = SB.cantBloquesLibres - 1; // Actualizamos cantidad de bloques libres en el SB
                
                if (bwrite(posSB, &SB) == -1){ // Guardamos el SB
                    fprintf(stderr, RED "Error en ficheros_basico.c reservar_bloque() --> %d: %s\n" RESET, errno, strerror(errno));
                    return -1;
                }
                
                unsigned char bufferVacio[BLOCKSIZE]; // Buffer de ceros
                memset(bufferVacio, '\0', BLOCKSIZE); // Grabamos un buffer de ceros en la posición nbloque
                if (bwrite(nbloque, &bufferVacio) == -1){
                    fprintf(stderr, RED "Error en ficheros_basico.c reservar_bloque() --> %d: %s\nImposible escribir buffer vacio" RESET, errno, strerror(errno));
                    return -1;
                }
                return nbloque;
            }
        }
    }
    fprintf(stderr, RED "Error en ficheros_basico.c reservar_bloque() --> %d: %s\nNo es valido" RESET, errno, strerror(errno));
    return -1;
}

/**
 * Es simplemente usar el escribir_bit() para liberar el bit del bloque correspondiente en el MB.

 * Esta función marca como libre (0) el bit correspondiente al bloque físico 'nbloque' 
 * en el mapa de bits (MB), actualiza el superbloque incrementando la cantidad de bloques libres 
 * y guarda los cambios en el superbloque.
 *
 * Pasos principales:
 * 1. Marca el bloque como libre en el MB utilizando escribir_bit().
 * 2. Incrementa la cantidad de bloques libres en el superbloque.
 * 3. Guarda el superbloque actualizado.
 * 4. Devuelve el número del bloque liberado.
 *
 * @param nbloque Número del bloque físico a liberar.
 * @return El número del bloque liberado.
 */
int liberar_bloque(unsigned int nbloque){ 
    escribir_bit(nbloque, 0);
    struct superbloque sb;

    if (bread(posSB, &sb) == -1){
        fprintf(stderr, RED "ficheros_basico.c: Error con el bread() de liberar_bloque()\n" RESET);
        return FALLO;
    }

    sb.cantBloquesLibres++;
    if (bwrite(posSB, &sb) == -1){
        fprintf(stderr, RED "ficheros_basico.c: Error con el bwrite() de liberar_bloque()\n" RESET);
        return FALLO;
    }
    return nbloque;
}

/**
 * Escribe el contenido de un inodo en el array de inodos del sistema de ficheros.
 *
 * Esta función actualiza un inodo específico en el array de inodos, preservando el
 * contenido de los demás inodos del bloque al que pertenece. Utiliza el superbloque
 * para localizar el array de inodos y realiza la escritura por bloques.
 *
 * Pasos principales:
 * 1. Leer el superbloque
 * 2. Calcular el bloque absoluto del inodo (ninodo / inodos por bloque) y la posición del inodo dentro del bloque (ninodo % inodos por bloque).
 * 3. Leer el bloque absoluto del inodo y guardarlo en un buffer.
 * 4. Copiar el inodo que queremos escribir en la posición correspondiente del buffer.
 * 5. Escribir el buffer modificado en el bloque absoluto del inodo.
 *
 * @param ninodo Número del inodo a escribir.
 * @param inodo Puntero a la estructura 'struct inodo' con los datos a escribir.
 * @return EXITO (0) si la operación se realiza correctamente, FALLO (-1) en caso de error.
 */
int escribir_inodo(unsigned int ninodo, struct inodo *inodo) { 
    struct superbloque SB;
    if (bread(posSB, &SB) == FALLO){
        fprintf(stderr, RED "ficheros_basico.c: Error en la lectura de superbloque en escribir_inodo()" RESET);
        return FALLO;
    }

    struct inodo inodos[BLOCKSIZE / INODOSIZE];
    unsigned int nbloqueabs = SB.posPrimerBloqueAI + (ninodo / (BLOCKSIZE / INODOSIZE));
    if (bread(nbloqueabs, inodos) == FALLO) {
        fprintf(stderr, RED "ficheros_basico.c: Error en la lectura del bloque indicado en escribir_inodo()" RESET);
        return FALLO;
    }
    
    inodos[ninodo % (BLOCKSIZE / INODOSIZE)] = *inodo; // asignación

    if (bwrite(nbloqueabs, inodos) == FALLO){ // El bloque modificado lo escribimos en el dispositivo virtual utilizando la función bwrite().
        fprintf(stderr, RED "ficheros_basico.c: Error al escribir de nuevo los inodos en escribir_inodo()" RESET);
        return FALLO;
    }

    return EXITO;
}

/**
 * Este método se encarga de leer un inodo del array de inodos.

 *
 * Pasos principales:
 * 1. Leer el superbloque para poder localizar el array de inodos.
 * 2. Encontrar la posición absoluta del bloque que contiene el inodo que queremos leer.
 * 3. Leer el bloque del inodo y guardarlo en un buffer.
 * 4. Copiar el inodo que queremos leer en la variable inodo, el parámetro de entrada.
 *
 * @param ninodo Número del inodo a leer.
 * @param inodo Puntero a la estructura 'struct inodo' donde se almacenará el inodo leído.
 * @return EXITO (0) si la operación se realiza correctamente, FALLO (-1) en caso de error.
 */
int leer_inodo(unsigned int ninodo, struct inodo *inodo){ 
    struct superbloque SB; 
    if (bread(posSB, &SB) == FALLO){
        fprintf(stderr, RED "ficheros_basico.c: Error en la lectura de superbloque en leer_inodo()" RESET);
        return FALLO;
    }

    struct inodo inodos[BLOCKSIZE / INODOSIZE];
    unsigned int nbloqueabs = SB.posPrimerBloqueAI + (ninodo / (BLOCKSIZE / INODOSIZE));

    
    if (bread(nbloqueabs, inodos) == FALLO){
        fprintf(stderr, RED "ficheros_basico.c: Error en la lectura del bloque indicado en leer_inodo()" RESET);
        return FALLO;
    }

    *inodo = inodos[ninodo % (BLOCKSIZE / INODOSIZE)];
    return EXITO;
}

/**
 * Reserva un inodo libre en el sistema de ficheros.
 *
 * Esta función encuentra el primer inodo libre (almacenado en el superbloque), lo inicializa
 * con los valores proporcionados y lo marca como ocupado. Además, actualiza la lista enlazada
 * de inodos libres y el superbloque. Finalmente, devuelve el número del inodo reservado.
 *
 * Pasos principales:
 * 1. Comprueba si hay inodos libres en el superbloque. Si no hay, devuelve un error.
 * 2. Obtiene la posición del primer inodo libre y actualiza la lista enlazada de inodos libres.
 * 3. Inicializa el inodo con los valores proporcionados:
 *    - tipo: Tipo del inodo (pasado como argumento).
 *    - permisos: Permisos del inodo (pasado como argumento).
 *    - Otros campos como enlaces, tamaño lógico, timestamps y punteros se inicializan a valores predeterminados.
 * 4. Escribe el inodo inicializado en su posición utilizando escribir_inodo().
 * 5. Actualiza el superbloque (decrementa la cantidad de inodos libres) y lo reescribe.
 * 6. Devuelve el número del inodo reservado.
 *
 * @param tipo Tipo del inodo a reservar ('f', 'd', etc.).
 * @param permisos Permisos del inodo (valores octales como 0644).
 * @return El número del inodo reservado en caso de éxito, o FALLO (-1) en caso de error.
 */
int reservar_inodo(unsigned char tipo, unsigned char permisos){ 
    struct superbloque SB;
    unsigned int posInodoReservado;

    // 1. Comprobar si hay inodos libres y si no hay inodos libres indicar error y salir.
    if (bread(posSB, &SB) == FALLO){ // Leer el superbloque
        fprintf(stderr, RED "ficheros_basico.c: Error al leer el superbloque en reservar_inodo()\n" RESET);
        return FALLO;
    }

    if (SB.cantInodosLibres == 0){ // Comprobar si hay inodos libres
        fprintf(stderr, RED "ficheros_basico.c: No hay inodos libres disponibles en reservar_inodo()\n" RESET);
        return FALLO;
    }

    posInodoReservado = SB.posPrimerInodoLibre;
    struct inodo inodo;
    if (leer_inodo(posInodoReservado, &inodo) == FALLO){
        fprintf(stderr, RED "ficheros_basico.c: Error al leer_inodo() en reservar_inodo()\n" RESET);
        return FALLO;
    }

    SB.cantInodosLibres--;
    SB.posPrimerInodoLibre = inodo.punterosDirectos[0];


    inodo.tipo = tipo;
    inodo.permisos = permisos;
    inodo.nlinks = 1;
    inodo.tamEnBytesLog = 0;

    //timestamps de creación para todos los campos de fecha y hora: time(NULL)
    inodo.atime = time(NULL);
    inodo.mtime = time(NULL);
    inodo.ctime = time(NULL);
    inodo.btime = time(NULL);  // BIRTH TIME del inodo

    inodo.tamEnBytesLog = 0;
    inodo.numBloquesOcupados = 0;

    // 2. Actualizar la lista enlazada de inodos libres de tal manera que el superbloque apunte al siguiente de la lista.
    // Tendremos la precaución de guardar en una variable auxiliar posInodoReservado cual era el primer inodo libre, ya que éste es el que hemos de devolver.
    // Guardar en una variable auxiliar posInodoReservado cual era el primer inodo libre

    for (int i = 0; i < 12; i++){
        inodo.punterosDirectos[i] = 0;
    }
    
    for (int j = 0; j < 3; j++){ // Indirectos
        inodo.punterosIndirectos[j] = 0;
    }
    escribir_inodo(posInodoReservado, &inodo);
    // 5. Decrementar la cantidad de inodos libres, y reescribir el superbloque.

    if (bwrite(posSB, &SB) == FALLO){
        fprintf(stderr, RED "ficheros_basico.c: Error en bwrite() en reservar_inodo()\n" RESET);
        return FALLO;
    }

    return posInodoReservado; // 6. Devolver posInodoReservado.
}

/* ----------------------------------------
                NIVEL 4
---------------------------------------- */
/* 
Este método se encarga de obtener el rango del bloque lógico (nblogico) y el puntero correspondiente (ptr) en función del inodo.
 * @return 0 si el bloque lógico es directo, 1 si es indirecto simple, 2 si es indirecto doble, 3 si es indirecto triple.
*/

int obtener_nRangoBL(struct inodo *inodo, unsigned int nblogico, unsigned int *ptr){
    if (nblogico < DIRECTOS){
        *ptr = inodo->punterosDirectos[nblogico];
        return 0;
    }else if (nblogico < INDIRECTOS0){
        *ptr = inodo->punterosIndirectos[0];
        return 1;
    }else if (nblogico < INDIRECTOS1){
        *ptr = inodo->punterosIndirectos[1];
        return 2;
    }else if (nblogico < INDIRECTOS2){
        *ptr = inodo->punterosIndirectos[2];
        return 3;
    }else{
        *ptr = 0;
        fprintf(stderr, RED "ficheros_basico.c: Bloque lógico fuera de rango en obtener_nRangoBL()" RESET);
        return FALLO;
    }
}

/*
Este método se encarga de obtener el índice del bloque lógico (nblogico) en función del nivel de punteros (nivel_punteros).
@return  -1 si no se encuentra el índice, o el índice correspondiente al bloque lógico.
*/
int obtener_indice(unsigned int nblogico, int nivel_punteros){
    if (nblogico < DIRECTOS){
        return nblogico;
    }else if (nblogico < INDIRECTOS0){
        return nblogico - DIRECTOS;
    }else if (nblogico < INDIRECTOS1){
        if (nivel_punteros == 2){
            return (nblogico - INDIRECTOS0) / NPUNTEROS;
        }else if (nivel_punteros == 1){
            return (nblogico - INDIRECTOS0) % NPUNTEROS;
        }
    }else if (nblogico < INDIRECTOS2){
        if (nivel_punteros == 3){
            return (nblogico - INDIRECTOS1) / (NPUNTEROS * NPUNTEROS);
        }else if (nivel_punteros == 2){
            return ((nblogico - INDIRECTOS1) % (NPUNTEROS * NPUNTEROS)) / NPUNTEROS;
        }else if (nivel_punteros == 1){
            return ((nblogico - INDIRECTOS1) % (NPUNTEROS * NPUNTEROS)) % NPUNTEROS;
        }
    }
    return FALLO;
}

/**
 * Traduce un bloque lógico de un inodo a su correspondiente bloque físico.
 *
 * Esta función obtiene el número de bloque físico asociado a un bloque lógico
 * de un inodo. Gestiona los diferentes rangos de punteros (directos e indirectos)
 * del inodo y permite tanto consultar como reservar bloques físicos según el
 * valor del parámetro 'reservar'.
 *
 * Comportamiento:
 * - Si 'reservar' es 0, la función solo consulta:
 *   - Devuelve el bloque físico si existe.
 *   - Devuelve -1 si no existe el bloque físico.
 * - Si 'reservar' es 1, la función consulta y reserva:
 *   - Devuelve el bloque físico si existe.
 *   - Reserva un bloque físico si no existe y devuelve su posición.
 *
 * Además, si es necesario, reserva bloques intermedios de punteros y actualiza
 * el inodo (incluyendo el campo 'ctime' y el número de bloques ocupados).
 *
 * @param ninodo Número del inodo a consultar.
 * @param nblogico Número del bloque lógico a traducir.
 * @param reservar Indica si se debe reservar un bloque físico si no existe (1 para reservar, 0 para solo consultar).
 * @return El número del bloque físico correspondiente en caso de éxito, -1 si no existe (modo lectura), o FALLO (-1) en caso de error.
 */
int traducir_bloque_inodo(unsigned int ninodo, unsigned int nblogico, unsigned char reservar){
    
    unsigned int ptr, ptr_ant, guardarinodo;
    int nRangoBL, nivel_punteros, indice;
    unsigned int buffer[NPUNTEROS];
    struct inodo inodo;
    
    guardarinodo = ptr = ptr_ant = 0;

    if (leer_inodo(ninodo, &inodo) == FALLO){
        return FALLO;
    }

    // obtención de los bloques de punteros intermedios
    nRangoBL = obtener_nRangoBL(&inodo, nblogico, &ptr);

    nivel_punteros = nRangoBL;
    while (nivel_punteros > 0) {
        if (ptr == 0) { // no cuelgan bloques de punteros
            if (reservar == 0) { // si reservar==0 no podremos reservarlos
                return -1;
            }
            else {
                guardarinodo = 1;
                // reservaremos el bloque de punteros, modificaremos
                // el inodo y si el bloque cuelga directamente del inodo
                // haremos que apunte al bloque de punteros
                ptr = reservar_bloque();

                inodo.numBloquesOcupados++;
                inodo.ctime = time(NULL);
                if (nivel_punteros == nRangoBL) { // CUELGA DIRECTAMENTE
                    // inodo apuntará al bloque de punteros
                    inodo.punterosIndirectos[nRangoBL - 1] = ptr;
#if DEBUGLVL4
                    fprintf(stderr, GRAY "traducir_bloque_inodo()→ inodo.punterosIndirectos[%d] = %d \n" RESET, nRangoBL, ptr);
#endif
                }
                else{
                    // si el inodo no apunta directamente a este bloque, deberemos
                    // guardarlo en el dispositivo para formar la estructura.
                    buffer[indice] = ptr;
#if DEBUGLVL4
                    fprintf(stderr, GRAY "traducir_bloque_inodo()→punteros_nivel%d[%d] = %d \n" RESET, nivel_punteros + 1, indice, ptr);
#endif
                    if (bwrite(ptr_ant, buffer) == FALLO){
                        return FALLO;
                    }
                }
                // limpiar, por si acabamos guardando basura.
                memset(buffer, 0, BLOCKSIZE);
            }
        }
        else{ // los bloques de punteros existen, por tanto
            // los guardaremos en el dispositivo virtual para
            // formar la estructura.
            if (bread(ptr, buffer) == FALLO){
                return FALLO;
            }
        }
        indice = obtener_indice(nblogico, nivel_punteros);
        ptr_ant = ptr;        // guardamos el puntero actual
        ptr = buffer[indice]; // y lo desplazamos al siguiente nivel

        nivel_punteros--;
    }
    if (ptr == 0){ // BLOQUE DE DATOS NO EXISTE
        if (reservar == 0){ // MODO LECTURA
            return FALLO;
        }
        else{
            guardarinodo = 1;
            // modo escritura, reservamos el bloque y
            // modificamos los datos del inodo
            ptr = reservar_bloque();
            inodo.numBloquesOcupados++;
            inodo.ctime = time(NULL);

            if (nRangoBL == 0){ // bloque de datos cuelga directamente del inodo
                inodo.punterosDirectos[nblogico] = ptr;
            #if DEBUGLVL4
                fprintf(stderr, GRAY "[traducir_bloque_inodo()→ inodo.punterosDirectos[%d] = %d \n" RESET, nblogico, ptr);
            #endif
            }
            else{
                buffer[indice] = ptr; // asignamos la dirección del bloque de datos en el buffer
                #if DEBUGLVL4
                fprintf(stderr, GRAY "traducir_bloque_inodo()→punteros_nivel%d[%d] = %d \n" RESET, nivel_punteros + 1, indice, ptr);
                #endif
                if (bwrite(ptr_ant, buffer) == FALLO){
                    return FALLO;
                }
            }
        }
    }
    if (guardarinodo == 1)
    {
        if (escribir_inodo(ninodo, &inodo) == FALLO){
            fprintf(stderr, "traducir_bloque_inodo(): Error al escribir\n");
            return FALLO;
        }
    }
    return ptr;
}

/* ****** FIN NIVEL 4 ****** */

/* ----------------------------------------
                  NIVEL 6
---------------------------------------- */

/*
Esta función libera completamente un inodo, eliminando sus bloques de datos (llamándo a liberar_bloques_inodo) y marcándolo como libre.
@return: El número del inodo liberado o FALLO en caso de error.
*/
int liberar_inodo(unsigned int ninodo)
{
    // 1. Leer el inodo
    struct inodo inodo;
    if (leer_inodo(ninodo, &inodo) == FALLO) {
        return FALLO;
    }

    unsigned int numBloquesALiberar;
    // 2.Llamar a la función auxiliar liberar_bloques_inodo() para liberar todos los bloques del inodo
    numBloquesALiberar = liberar_bloques_inodo(0, &inodo);
    if (numBloquesALiberar == FALLO)
    {
        return FALLO;
    }

    // 3.Restar la cantidad de bloques liberados de la cantidad de bloques ocupados del inodo
    inodo.numBloquesOcupados -= numBloquesALiberar;

    // 4.Marcar el inodo como tipo libre y tamEnBytesLog=0
    inodo.tipo = 'l';
    inodo.tamEnBytesLog = 0;

    // 5.Actualizar la lista enlazada de inodos libres
    struct superbloque sb;
    if (bread(posSB, &sb) == FALLO)
    {
        return FALLO;
    }
    inodo.punterosDirectos[0] = sb.posPrimerInodoLibre;
    sb.posPrimerInodoLibre = ninodo;

    // 6.Incrementar la cantidad de inodos libres
    sb.cantInodosLibres++;

    // 7. Escribir el superbloque actualizado
    if (bwrite(posSB, &sb) == FALLO) return FALLO;

    // 8. Actualizar ctime
    time_t current_time = time(NULL);
    inodo.ctime = current_time;

    // 9. Escribir el inodo actualizado
    if (escribir_inodo(ninodo, &inodo) == FALLO) return FALLO;

    return ninodo; // 10. Devolver el nº del inodo liberado
}



















/*
    BASADO EN EL PSEUDOCÓDIGO DEL DOCUMENTO DE NIVEL 6 ***FUNCIÓN AUXILIAR RECURSIVA***
    "EJEMPLO DE ALGORITMO ITERATIVO CON LLAMADA A FUNCIÓN AUXILIAR RECURSIVA PARA LIBERAR LOS BLOQUES QUE CUELGAN DE PUNTEROSINDIRECTOS[] (optimizada con saltos, minimizando breads y bwrites)"
*/
 
int total_breads = 0, total_bwrites = 0; //Contadores

/*
Esta función borra los bloques de datos asociados al inodo, tanto directos como indirectos.

@return: El número de bloques liberados o FALLO en caso de error.
1. Verifica si el archivo está vacío. Si es así, retorna 0.
2. Calcula el último bloque lógico del inodo.
3. Llama a la función liberar_directos() para liberar los bloques directos.
4. Libera los bloques indirectos de forma recursiva.
*/
int liberar_bloques_inodo(unsigned int primerBL, struct inodo *inodo)
{ 
    unsigned int nivel_punteros = 0, nBL = primerBL, ultimoBL, ptr = 0;
    int nRangoBL = 0, liberados = 0, eof = 0;
// Verificar si el archivo está vacío:
    if (inodo->tamEnBytesLog == 0){
        return 0;
    } 

    // Obtenemos el último bloque lógico del inodo
    if (inodo->tamEnBytesLog % BLOCKSIZE == 0){
        ultimoBL = inodo->tamEnBytesLog / BLOCKSIZE - 1;
    }else{
        ultimoBL = inodo->tamEnBytesLog / BLOCKSIZE;
    }

    #if DEBUGLVL6
    fprintf(stderr, GRAY "[liberar_bloques_inodo()→ primer BL: %u, último BL: %u]\n" RESET, primerBL, ultimoBL);
    #endif

    nRangoBL = obtener_nRangoBL(inodo, nBL, &ptr);
    if (nRangoBL == 0){ //Liberar bloques directos
        liberados += liberar_directos(&nBL, ultimoBL, inodo, &eof);
    }

    while (!eof){ //Liberar bloques indirectos
        nRangoBL = obtener_nRangoBL(inodo, nBL, &ptr);
        nivel_punteros = nRangoBL;
        // liberados += liberar_indirectos_recursivo(&nBL, primerBL, ultimoBL, inodo, nRangoBL, nivel_punteros, &ptr, &eof);
        liberados += liberar_indirectos_recursivo(&nBL, primerBL, ultimoBL, inodo, nRangoBL, nivel_punteros, &ptr, &eof, &total_breads, &total_bwrites); // NUEVO
    }
    #if DEBUGLVL6
    fprintf(stderr, GRAY "[liberar_bloques_inodo()→ total bloques liberados: %d, total_breads: %d, total_bwrites: %d]\n" RESET, liberados, total_breads, total_bwrites);
    #endif

    return liberados;
}


/*
Esta función elimina los bloques directos del inodo.
@return: El número de bloques liberados o FALLO en caso de error.
*/
int liberar_directos(unsigned int *nBL, unsigned int ultimoBL, struct inodo *inodo, int *eof)
{
    int liberados = 0;
    // Recorremos los punteros directos del inodo desde el bloque lógico actual (*nBL)
    for (unsigned int d = *nBL; d < DIRECTOS && !(*eof); d++){
        // Si el puntero directo apunta a un bloque de datos
        if (inodo->punterosDirectos[*nBL] != 0){
            liberar_bloque(inodo->punterosDirectos[*nBL]);
#if DEBUGLVL6
            fprintf(stderr, GRAY "[liberar_bloques_inodo()→ liberado BF %u de datos para BL %u]\n" RESET, inodo->punterosDirectos[*nBL], *nBL);
#endif
            inodo->punterosDirectos[*nBL] = 0;
            liberados++;
        }
        *nBL = *nBL + 1;
        if (*nBL > ultimoBL){
            *eof = 1;
        } // Fin del archivo
    }

    return liberados;
}


/*
Este método libera los bloques de punteros indirectos de un inodo, tanto simples como dobles y triples.
@return: El número de bloques liberados o FALLO en caso de error.
*/
int liberar_indirectos_recursivo(unsigned int *nBL, unsigned int primerBL, unsigned int ultimoBL, struct inodo *inodo, int nRangoBL, unsigned int nivel_punteros, unsigned int *ptr, int *eof, int *total_breads, int *total_bwrites)
{ 
    int liberados = 0, indice_inicial;
    unsigned int bloquePunteros[NPUNTEROS], bloquePunteros_Aux[NPUNTEROS], bufferCeros[NPUNTEROS];
    memset(bufferCeros, 0, BLOCKSIZE); // Buffer de 0s para comparación

    if (*ptr) {// Si existe un bloque de punteros
        indice_inicial = obtener_indice(*nBL, nivel_punteros); // Se obtiene el índice inicial según el bloque lógico actual y el nivel
        if (indice_inicial == 0 || *nBL == primerBL) { 
            // Solo leemos el bloque si no estaba ya cargado en memoria
            if (bread(*ptr, bloquePunteros) == -1){
                return FALLO;
            }
            (*total_breads)++; // Contabilizamos la lectura
            memcpy(bloquePunteros_Aux, bloquePunteros, BLOCKSIZE); // Guardamos una copia para detectar cambios
        }

        // Recorremos las entradas del bloque de punteros desde indice_inicial hasta NPUNTEROS
        for (unsigned int i = indice_inicial; i < NPUNTEROS && !(*eof); i++){
            if (bloquePunteros[i] != 0){
                if (nivel_punteros == 1){
                    // En nivel 1, la entrada apunta directamente a un bloque de datos
                    liberar_bloque(bloquePunteros[i]);
#if DEBUGLVL6
                    fprintf(stderr, GRAY "[liberar_bloques_inodo()→ liberado BF %u de datos para BL %u]\n" RESET, bloquePunteros[i], *nBL);
#endif
                    bloquePunteros[i] = 0;
                    liberados++;
                    (*nBL)++; // Se procesa un bloque lógico
                }
                else{
                    // Para niveles mayores, se llama recursivamente
                    liberados += liberar_indirectos_recursivo(nBL, primerBL, ultimoBL, inodo, nRangoBL, nivel_punteros - 1, &bloquePunteros[i], eof, total_breads, total_bwrites);
                }
            }
            else{ 
                #if DEBUGLVL6N //PARA EVITAR QUE DE WARNING
                unsigned int bl_actual = *nBL; //NUEVO
                #endif
                // Mejora2: Si la entrada ya es 0, se salta el número de bloques lógicos que cubre:
                switch (nivel_punteros){
                    case 1:
                        *nBL = *nBL + 1;
                        break;
                    case 2:
                        *nBL += NPUNTEROS;
                        break;
                    case 3:
                        *nBL += NPUNTEROS * NPUNTEROS;
                        break;
                    default:
                        break;
                }

                // NUEVO
                #if DEBUGLVL6N
                    fprintf(stderr, GRAY "[liberar_bloques_inodo()→ Estamos en el BL %u y saltamos hasta el BL %u]\n" RESET, bl_actual, *nBL);
                #endif

            }
            if (*nBL > ultimoBL){
                *eof = 1;
            }
        }

        // Al finalizar, se comprueba si el bloque de punteros ha sido modificado:
        if (memcmp(bloquePunteros, bloquePunteros_Aux, BLOCKSIZE) != 0){
            // Si el bloque modificado es totalmente cero, se libera (Mejora1)
            if (memcmp(bloquePunteros, bufferCeros, BLOCKSIZE) == 0){
                liberar_bloque(*ptr);
#if DEBUGLVL6
                fprintf(stderr, GRAY "[liberar_bloques_inodo()→ liberado BF %u de punteros_nivel%d correspondiente al BL %u]\n" RESET, *ptr, nivel_punteros, *nBL);
#endif
                liberados++;
                *ptr = 0;
                // Se salta el rango completo que ese bloque habría abarcado:
                switch (nivel_punteros){
                    case 1:
                        *nBL = *nBL + 1;
                        break;
                    case 2:
                        *nBL += NPUNTEROS;
                        break;
                    case 3:
                        *nBL += NPUNTEROS * NPUNTEROS;
                        break;
                    default:
                        break;
                }
            }
            else{
                // Si quedan punteros no nulos, se escribe el bloque modificado
                if (bwrite(*ptr, bloquePunteros) == FALLO)
                    return FALLO;
                (*total_bwrites)++;

                //NUEVO
                #if DEBUGLVL6N 
                    fprintf(stderr, GRAY "[liberar_bloques_inodo()→ salvado BF %u de punteros_nivel%d correspondiente al BL %u]\n" RESET, *ptr, nivel_punteros, *nBL);
                #endif
            }
        }
    }
    else { // Si *ptr es 0 (es decir, el puntero ya estaba vacío) y es un puntero del inodo, se realizan saltos según el nivel:
        switch (nRangoBL){
            case 1:
                *nBL = INDIRECTOS0;
                break;
            case 2:
                *nBL = INDIRECTOS1;
                break;
            case 3:
                *nBL = INDIRECTOS2;
                break;
            default:
                break;
        }
    }

    return liberados;
}