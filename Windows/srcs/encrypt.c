long long potencia_mod(long long base, long long exponente, long long modulo) {
    long long resultado = 1;

    while (exponente > 0) {

        if (exponente % 2 == 1) {
            resultado = (resultado * base) % modulo;
        }

        base = (base * base) % modulo;
        exponente = exponente / 2;
    }

    return resultado;
}

int encrypt(char *str) {

    // RSA
    long long n = 55;
    long long e = 3;
    long long d = 27;

    char letra;

    printf("Introduce una letra: ");
    scanf(" %c", &letra);

    letra = toupper(letra);

    // Convertimos A-Z a 0-25
    long long mensaje = letra - 'A';


    long long cifrado = potencia_mod(mensaje, e, n);

    long long descifrado = potencia_mod(cifrado, d, n);

    char letra_descifrada = descifrado + 'A';

    printf("\nLetra original:    %c", letra);
    printf("\nNumero:             %lld", mensaje);
    printf("\nCifrado:            %lld", cifrado);
    printf("\nDescifrado:         %lld", descifrado);
    printf("\nLetra recuperada:   %c\n", letra_descifrada);

    return 0;
}