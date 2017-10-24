#include "byzance.h"
#include "platform.h"

#include "mbedtls/ssl.h"
#include "entropy.h"
#include "ctr_drbg.h"
#include "error.h"
#include "base64.h"
#include "sha512.h"
#include "TCPSocket.h"
#include "TLSSocket.h"
/*#include "mbedtls/net_sockets.h"
#include "https_request.h"
#include "http_response.h"*/
#include "mbed.h"
#include "NetworkStack.h"

#include "EthernetInterface.h"
#include "TCPSocket.h"

#include "mbedtls/platform.h"
#include "mbedtls/ssl.h"
#include "mbedtls/entropy.h"
#include "mbedtls/ctr_drbg.h"
#include "mbedtls/error.h"






/*
 * Prototyp, který bude vybírat, kam se konzole vypisuje
 */
void to_computer(const char* format, ...);


// speciální funkce, do které program skočí dřív než do initu
// slouží hlavně k zapnutí ByzanceLoggeru, aby se mohly logovat i hlášky z Byzance::init a connect
void pre_init(){


	ByzanceLogger::set_level(LOGGER_LEVEL_TRACE);
	ByzanceLogger::enable_prefix(false);
}



#if DEBUG_LEVEL > 0
#include "mbedtls/debug.h"
#endif

namespace {

const char *HTTPS_SERVER_NAME = "os.mbed.com";
const int HTTPS_SERVER_PORT = 443;
const int RECV_BUFFER_SIZE = 600;

const char HTTPS_PATH[] = "/media/uploads/mbed_official/hello.txt";

/* Test related data */
const char *HTTPS_OK_STR = "200 OK";
const char *HTTPS_HELLO_STR = "Hello world!";

/* personalization string for the drbg */
//const char *DRBG_PERS = "mbed TLS helloword client";

/* List of trusted root CA certificates
 * currently only GlobalSign, the CA for os.mbed.com
 *
 * To add more than one root, just concatenate them.

#define NOT_USE_CA_LE
#if defined(NOT_USE_CA_LE)
const char SSL_CA_PEM[] = "-----BEGIN CERTIFICATE-----\n"
    "MIIDdTCCAl2gAwIBAgILBAAAAAABFUtaw5QwDQYJKoZIhvcNAQEFBQAwVzELMAkG\n"
    "A1UEBhMCQkUxGTAXBgNVBAoTEEdsb2JhbFNpZ24gbnYtc2ExEDAOBgNVBAsTB1Jv\n"
    "b3QgQ0ExGzAZBgNVBAMTEkdsb2JhbFNpZ24gUm9vdCBDQTAeFw05ODA5MDExMjAw\n"
    "MDBaFw0yODAxMjgxMjAwMDBaMFcxCzAJBgNVBAYTAkJFMRkwFwYDVQQKExBHbG9i\n"
    "YWxTaWduIG52LXNhMRAwDgYDVQQLEwdSb290IENBMRswGQYDVQQDExJHbG9iYWxT\n"
    "aWduIFJvb3QgQ0EwggEiMA0GCSqGSIb3DQEBAQUAA4IBDwAwggEKAoIBAQDaDuaZ\n"
    "jc6j40+Kfvvxi4Mla+pIH/EqsLmVEQS98GPR4mdmzxzdzxtIK+6NiY6arymAZavp\n"
    "xy0Sy6scTHAHoT0KMM0VjU/43dSMUBUc71DuxC73/OlS8pF94G3VNTCOXkNz8kHp\n"
    "1Wrjsok6Vjk4bwY8iGlbKk3Fp1S4bInMm/k8yuX9ifUSPJJ4ltbcdG6TRGHRjcdG\n"
    "snUOhugZitVtbNV4FpWi6cgKOOvyJBNPc1STE4U6G7weNLWLBYy5d4ux2x8gkasJ\n"
    "U26Qzns3dLlwR5EiUWMWea6xrkEmCMgZK9FGqkjWZCrXgzT/LCrBbBlDSgeF59N8\n"
    "9iFo7+ryUp9/k5DPAgMBAAGjQjBAMA4GA1UdDwEB/wQEAwIBBjAPBgNVHRMBAf8E\n"
    "BTADAQH/MB0GA1UdDgQWBBRge2YaRQ2XyolQL30EzTSo//z9SzANBgkqhkiG9w0B\n"
    "AQUFAAOCAQEA1nPnfE920I2/7LqivjTFKDK1fPxsnCwrvQmeU79rXqoRSLblCKOz\n"
    "yj1hTdNGCbM+w6DjY1Ub8rrvrTnhQ7k4o+YviiY776BQVvnGCv04zcQLcFGUl5gE\n"
    "38NflNUVyRRBnMRddWQVDf9VMOyGj/8N7yy5Y0b2qvzfvGn9LhJIZJrglfCm7ymP\n"
    "AbEVtQwdpf5pLGkkeB6zpxxxYu7KyJesF12KwvhHhm4qxFYxldBniYUr+WymXUad\n"
    "DKqC5JlR3XC321Y9YeRq4VzW9v493kHMB65jUr9TU/Qr6cf9tveCX4XSQRjbgbME\n"
    "HMUfpIBvFSDJ3gyICh3WZlXi/EjJKSZp4A==\n"
    "-----END CERTIFICATE-----\n";
#else
const char SSL_CA_PEM[] = "-----BEGIN CERTIFICATE-----\n\
MIIEkjCCA3qgAwIBAgIQCgFBQgAAAVOFc2oLheynCDANBgkqhkiG9w0BAQsFADA/\n\
MSQwIgYDVQQKExtEaWdpdGFsIFNpZ25hdHVyZSBUcnVzdCBDby4xFzAVBgNVBAMT\n\
DkRTVCBSb290IENBIFgzMB4XDTE2MDMxNzE2NDA0NloXDTIxMDMxNzE2NDA0Nlow\n\
SjELMAkGA1UEBhMCVVMxFjAUBgNVBAoTDUxldCdzIEVuY3J5cHQxIzAhBgNVBAMT\n\
GkxldCdzIEVuY3J5cHQgQXV0aG9yaXR5IFgzMIIBIjANBgkqhkiG9w0BAQEFAAOC\n\
AQ8AMIIBCgKCAQEAnNMM8FrlLke3cl03g7NoYzDq1zUmGSXhvb418XCSL7e4S0EF\n\
q6meNQhY7LEqxGiHC6PjdeTm86dicbp5gWAf15Gan/PQeGdxyGkOlZHP/uaZ6WA8\n\
SMx+yk13EiSdRxta67nsHjcAHJyse6cF6s5K671B5TaYucv9bTyWaN8jKkKQDIZ0\n\
Z8h/pZq4UmEUEz9l6YKHy9v6Dlb2honzhT+Xhq+w3Brvaw2VFn3EK6BlspkENnWA\n\
a6xK8xuQSXgvopZPKiAlKQTGdMDQMc2PMTiVFrqoM7hD8bEfwzB/onkxEz0tNvjj\n\
/PIzark5McWvxI0NHWQWM6r6hCm21AvA2H3DkwIDAQABo4IBfTCCAXkwEgYDVR0T\n\
AQH/BAgwBgEB/wIBADAOBgNVHQ8BAf8EBAMCAYYwfwYIKwYBBQUHAQEEczBxMDIG\n\
CCsGAQUFBzABhiZodHRwOi8vaXNyZy50cnVzdGlkLm9jc3AuaWRlbnRydXN0LmNv\n\
bTA7BggrBgEFBQcwAoYvaHR0cDovL2FwcHMuaWRlbnRydXN0LmNvbS9yb290cy9k\n\
c3Ryb290Y2F4My5wN2MwHwYDVR0jBBgwFoAUxKexpHsscfrb4UuQdf/EFWCFiRAw\n\
VAYDVR0gBE0wSzAIBgZngQwBAgEwPwYLKwYBBAGC3xMBAQEwMDAuBggrBgEFBQcC\n\
ARYiaHR0cDovL2Nwcy5yb290LXgxLmxldHNlbmNyeXB0Lm9yZzA8BgNVHR8ENTAz\n\
MDGgL6AthitodHRwOi8vY3JsLmlkZW50cnVzdC5jb20vRFNUUk9PVENBWDNDUkwu\n\
Y3JsMB0GA1UdDgQWBBSoSmpjBH3duubRObemRWXv86jsoTANBgkqhkiG9w0BAQsF\n\
AAOCAQEA3TPXEfNjWDjdGBX7CVW+dla5cEilaUcne8IkCJLxWh9KEik3JHRRHGJo\n\
uM2VcGfl96S8TihRzZvoroed6ti6WqEBmtzw3Wodatg+VyOeph4EYpr/1wXKtx8/\n\
wApIvJSwtmVi4MFU5aMqrSDE6ea73Mj2tcMyo5jMd6jmeWUHK8so/joWUoHOUgwu\n\
X4Po1QYz+3dszkDqMp4fklxBwXRsW10KXzPMTZ+sOPAveyxindmjkW8lGy+QsRlG\n\
PfZ+G6Z6h7mjem0Y+iWlkYcV4PIWL1iwBi8saCbGS5jN2p8M+X+Q7UNKEkROb3N6\n\
KOqkqm57TH2H3eDJAkSnh6/DNFu0Qg==\n\
-----END CERTIFICATE-----\n";
#endif*/
}


/**
 * \brief HelloHTTPS implements the logic for fetching a file from a webserver
 * using a TCP socket and parsing the result.
 */
class HelloHTTPS {
public:
    /**
     * HelloHTTPS Constructor
     * Initializes the TCP socket, sets up event handlers and flags.
     *
     * @param[in] domain The domain name to fetch from
     * @param[in] port The port of the HTTPS server
     */
    HelloHTTPS(const char * domain, const uint16_t port, NetworkInterface *net_iface) :
            _domain(domain), _port(port)
    {

        _gothello = false;
        _got200 = false;
        _bpos = 0;
        _request_sent = 0;
        _tcpsocket = new TCPSocket(net_iface);
        if(_tcpsocket == NULL){
        	printf("tcp socket is null!\n");
        }
        _tcpsocket->set_blocking(false);
        _buffer[RECV_BUFFER_SIZE - 1] = 0;

        mbedtls_entropy_init(&_entropy);
        mbedtls_ctr_drbg_init(&_ctr_drbg);
        mbedtls_x509_crt_init(&_cacert);
        mbedtls_ssl_init(&_ssl);
        mbedtls_ssl_config_init(&_ssl_conf);
    }
    /**
     * HelloHTTPS Desctructor
     */
    ~HelloHTTPS() {
        mbedtls_entropy_free(&_entropy);
        mbedtls_ctr_drbg_free(&_ctr_drbg);
        mbedtls_x509_crt_free(&_cacert);
        mbedtls_ssl_free(&_ssl);
        mbedtls_ssl_config_free(&_ssl_conf);
        _tcpsocket->close();
        delete _tcpsocket;
    }
    /**
     * Start the test.
     *
     * Starts by clearing test flags, then resolves the address with DNS.
     *
     * @param[in] path The path of the file to fetch from the HTTPS server
     * @return SOCKET_ERROR_NONE on success, or an error code on failure
     */
    void startTest(const char *path) {

        /* Initialize the flags */
        _got200 = false;
        _gothello = false;
        _disconnected = false;
        _request_sent = false;

        /*
         * Initialize TLS-related stuf.
         */
        int ret;
        if ((ret = mbedtls_ctr_drbg_seed(&_ctr_drbg, mbedtls_entropy_func, &_entropy,
                          (const unsigned char *) DRBG_PERS,
                          sizeof (DRBG_PERS))) != 0) {
            print_mbedtls_error("mbedtls_crt_drbg_init", ret);
            return;
        }

        if ((ret = mbedtls_x509_crt_parse(&_cacert, (const unsigned char *) SSL_CA_PEM,
                           sizeof (SSL_CA_PEM))) != 0) {
            print_mbedtls_error("mbedtls_x509_crt_parse", ret);
            return;
        }

        if ((ret = mbedtls_ssl_config_defaults(&_ssl_conf,
                        MBEDTLS_SSL_IS_CLIENT,
                        MBEDTLS_SSL_TRANSPORT_STREAM,
                        MBEDTLS_SSL_PRESET_DEFAULT)) != 0) {
            print_mbedtls_error("mbedtls_ssl_config_defaults", ret);
            return;
        }

        mbedtls_ssl_conf_ca_chain(&_ssl_conf, &_cacert, NULL);
        mbedtls_ssl_conf_rng(&_ssl_conf, mbedtls_ctr_drbg_random, &_ctr_drbg);

        /* It is possible to disable authentication by passing
         * MBEDTLS_SSL_VERIFY_NONE in the call to mbedtls_ssl_conf_authmode()
         */
        mbedtls_ssl_conf_authmode(&_ssl_conf, MBEDTLS_SSL_VERIFY_REQUIRED);

#if DEBUG_LEVEL > 0
        mbedtls_ssl_conf_verify(&_ssl_conf, my_verify, NULL);
        mbedtls_ssl_conf_dbg(&_ssl_conf, my_debug, NULL);
        mbedtls_debug_set_threshold(DEBUG_LEVEL);
#endif

        if ((ret = mbedtls_ssl_setup(&_ssl, &_ssl_conf)) != 0) {
            print_mbedtls_error("mbedtls_ssl_setup", ret);
            return;
        }

        mbedtls_ssl_set_hostname(&_ssl, HTTPS_SERVER_NAME);

        mbedtls_ssl_set_bio(&_ssl, static_cast<void *>(_tcpsocket),
                                   ssl_send, ssl_recv, NULL );
        //return;

        /* Connect to the server */
        printf("Connecting with %s\r\n", _domain);
        _tcpsocket->set_blocking(true);
        _tcpsocket->set_timeout(2000);
        ret = _tcpsocket->connect(_domain, _port);
        if (ret != NSAPI_ERROR_OK) {
            printf("Failed to connect\r\n");
            printf("MBED: Socket Error: %d\r\n", ret);
            _tcpsocket->close();
            return;
        }

       /* Start the handshake, the rest will be done in onReceive() */
        printf("Starting the TLS handshake...\r\n");
        do {
            ret = mbedtls_ssl_handshake(&_ssl);
        } while (ret != 0 && (ret == MBEDTLS_ERR_SSL_WANT_READ ||
                ret == MBEDTLS_ERR_SSL_WANT_WRITE));
        if (ret < 0) {
            print_mbedtls_error("mbedtls_ssl_handshake", ret);
            _tcpsocket->close();
            return;
        }

        /* Fill the request buffer */
        _bpos = snprintf(_buffer, sizeof(_buffer) - 1,
                         "GET %s HTTP/1.1\nHost: %s\n\n", path, HTTPS_SERVER_NAME);
        printf("data:\n%s",_bpos);
        int offset = 0;
        do {
            ret = mbedtls_ssl_write(&_ssl,
                                    (const unsigned char *) _buffer + offset,
                                    _bpos - offset);
            if (ret > 0)
              offset += ret;
        } while (offset < _bpos && (ret > 0 || ret == MBEDTLS_ERR_SSL_WANT_READ ||
                ret == MBEDTLS_ERR_SSL_WANT_WRITE));
        if (ret < 0) {
            print_mbedtls_error("mbedtls_ssl_write", ret);
            _tcpsocket->close();
            return;
        }

        /* It also means the handshake is done, time to print info */
        printf("TLS connection to %s established\r\n", HTTPS_SERVER_NAME);

        const uint32_t buf_size = 1024;
        char *buf = new char[buf_size];
        mbedtls_x509_crt_info(buf, buf_size, "\r    ",
                        mbedtls_ssl_get_peer_cert(&_ssl));
        printf("Server certificate:\r\n%s\r", buf);

        uint32_t flags = mbedtls_ssl_get_verify_result(&_ssl);
        if( flags != 0 )
        {
            mbedtls_x509_crt_verify_info(buf, buf_size, "\r  ! ", flags);
            printf("Certificate verification failed:\r\n%s\r\r\n", buf);
        }
        else
            printf("Certificate verification passed\r\n\r\n");


        /* Read data out of the socket */
        offset = 0;
        do {
            ret = mbedtls_ssl_read(&_ssl, (unsigned char *) _buffer + offset,
                                   sizeof(_buffer) - offset - 1);
            if (ret > 0)
              offset += ret;

            /* Check each of the flags */
            _buffer[offset] = 0;
            _got200 = _got200 || strstr(_buffer, HTTPS_OK_STR) != NULL;
            _gothello = _gothello || strstr(_buffer, HTTPS_HELLO_STR) != NULL;
        } while ( (!_got200 || !_gothello) &&
                (ret > 0 || ret == MBEDTLS_ERR_SSL_WANT_READ ||
                ret == MBEDTLS_ERR_SSL_WANT_WRITE));
        if (ret < 0) {
            print_mbedtls_error("mbedtls_ssl_read", ret);
            delete[] buf;
            _tcpsocket->close();
            return;
        }
        _bpos = static_cast<size_t>(offset);

        _buffer[_bpos] = 0;

        /* Close socket before status */
        _tcpsocket->close();

        /* Print status messages */
        printf("HTTPS: Received %d chars from server\r\n", _bpos);
        printf("HTTPS: Received 200 OK status ... %s\r\n", _got200 ? "[OK]" : "[FAIL]");
        printf("HTTPS: Received '%s' status ... %s\r\n", HTTPS_HELLO_STR, _gothello ? "[OK]" : "[FAIL]");
        printf("HTTPS: Received message:\r\n\r\n");
        printf("%s", _buffer);

        delete[] buf;
    }

protected:
    /**
     * Helper for pretty-printing mbed TLS error codes
     */
    static void print_mbedtls_error(const char *name, int err) {
        char buf[128];
        mbedtls_strerror(err, buf, sizeof (buf));
        printf("%s() failed: -0x%04x (%d): %s\r\n", name, -err, err, buf);
    }

#if DEBUG_LEVEL > 0
    /**
     * Debug callback for mbed TLS
     * Just prints on the USB serial port
     */
    static void my_debug(void *ctx, int level, const char *file, int line,
                         const char *str)
    {
        const char *p, *basename;
        (void) ctx;

        /* Extract basename from file */
        for(p = basename = file; *p != '\0'; p++) {
            if(*p == '/' || *p == '\\') {
                basename = p + 1;
            }
        }

        printf("%s:%04d: |%d| %s", basename, line, level, str);
    }

    /**
     * Certificate verification callback for mbed TLS
     * Here we only use it to display information on each cert in the chain
     */
    static int my_verify(void *data, mbedtls_x509_crt *crt, int depth, uint32_t *flags)
    {
        const uint32_t buf_size = 1024;
        char *buf = new char[buf_size];
        (void) data;

        printf("\nVerifying certificate at depth %d:\n", depth);
        mbedtls_x509_crt_info(buf, buf_size - 1, "  ", crt);
        printf("%s", buf);

        if (*flags == 0)
            printf("No verification issue for this certificate\n");
        else
        {
            mbedtls_x509_crt_verify_info(buf, buf_size, "  ! ", *flags);
            printf("%s\n", buf);
        }

        delete[] buf;
        return 0;
    }
#endif

    /**
     * Receive callback for mbed TLS
     */
    static int ssl_recv(void *ctx, unsigned char *buf, size_t len) {
        int recv = -1;
        TCPSocket *socket = static_cast<TCPSocket *>(ctx);
        recv = socket->recv(buf, len);

        if(NSAPI_ERROR_WOULD_BLOCK == recv){
            return MBEDTLS_ERR_SSL_WANT_READ;
        }else if(recv < 0){
            printf("Socket recv error %d\r\n", recv);
            return -1;
        }else{
            return recv;
        }
   }

    /**
     * Send callback for mbed TLS
     */
    static int ssl_send(void *ctx, const unsigned char *buf, size_t len) {
       int size = -1;
        TCPSocket *socket = static_cast<TCPSocket *>(ctx);
        size = socket->send(buf, len);

        if(NSAPI_ERROR_WOULD_BLOCK == size){
            return MBEDTLS_ERR_SSL_WANT_WRITE;
        }else if(size < 0){
            printf("Socket send error %d\r\n", size);
            return -1;
        }else{
            return size;
        }
    }

protected:
    TCPSocket* _tcpsocket;

    const char *_domain;            /**< The domain name of the HTTPS server */
    const uint16_t _port;           /**< The HTTPS server port */
    char _buffer[RECV_BUFFER_SIZE]; /**< The response buffer */
    size_t _bpos;                   /**< The current offset in the response buffer */
    volatile bool _got200;          /**< Status flag for HTTPS 200 */
    volatile bool _gothello;        /**< Status flag for finding the test string */
    volatile bool _disconnected;
    volatile bool _request_sent;

    mbedtls_entropy_context _entropy;
    mbedtls_ctr_drbg_context _ctr_drbg;
    mbedtls_x509_crt _cacert;
    mbedtls_ssl_context _ssl;
    mbedtls_ssl_config _ssl_conf;
};

void init(){
}

#define MALLOC_SIZE 512

char *get_pt(uint32_t i){
	char a=i%31;
	return &a;
}

void loop(){
	printf("starting TLS example\n");
	Thread::wait(10000);
    NetworkInterface* eth_iface=Byzance::_itf;
	while(eth_iface->get_ip_address()==NULL);
    const char *ip_addr = eth_iface->get_ip_address();
    if (ip_addr) {
        printf("Client IP Address is %s\r\n", ip_addr);
    } else {
        printf("No Client IP Address\r\n");
    }

        /*HelloHTTPS *hello = new HelloHTTPS(HTTPS_SERVER_NAME, HTTPS_SERVER_PORT, eth_iface);
    hello->startTest(HTTPS_PATH);
    delete hello;*/
    DigitalOut LD(Y14);
    TLSSocket *tls = new TLSSocket(eth_iface);
    tls->connect("httpbin.org",443);
    //uint8_t header[] = "GET /status/418 HTTP/1.1\nHost: https://httpbin.org\n";
    const uint8_t header[] = { /* Packet 13 */
    0x47, 0x45, 0x54, 0x20, 0x2f, 0x73, 0x74, 0x61,
    0x74, 0x75, 0x73, 0x2f, 0x34, 0x31, 0x38, 0x20,
    0x48, 0x54, 0x54, 0x50, 0x2f, 0x31, 0x2e, 0x31,
    0x0d, 0x0a, 0x48, 0x6f, 0x73, 0x74, 0x3a, 0x20,
    0x68, 0x74, 0x74, 0x70, 0x62, 0x69, 0x6e, 0x2e,
    0x6f, 0x72, 0x67, 0x0d, 0x0a, 0x43, 0x6f, 0x6e,
    0x6e, 0x65, 0x63, 0x74, 0x69, 0x6f, 0x6e, 0x3a,
    0x20, 0x6b, 0x65, 0x65, 0x70, 0x2d, 0x61, 0x6c,
    0x69, 0x76, 0x65, 0x0d, 0x0a, 0x43, 0x61, 0x63,
    0x68, 0x65, 0x2d, 0x43, 0x6f, 0x6e, 0x74, 0x72,
    0x6f, 0x6c, 0x3a, 0x20, 0x6d, 0x61, 0x78, 0x2d,
    0x61, 0x67, 0x65, 0x3d, 0x30, 0x0d, 0x0a, 0x55,
    0x73, 0x65, 0x72, 0x2d, 0x41, 0x67, 0x65, 0x6e,
    0x74, 0x3a, 0x20, 0x4d, 0x6f, 0x7a, 0x69, 0x6c,
    0x6c, 0x61, 0x2f, 0x35, 0x2e, 0x30, 0x20, 0x28,
    0x57, 0x69, 0x6e, 0x64, 0x6f, 0x77, 0x73, 0x20,
    0x4e, 0x54, 0x20, 0x31, 0x30, 0x2e, 0x30, 0x3b,
    0x20, 0x57, 0x69, 0x6e, 0x36, 0x34, 0x3b, 0x20,
    0x78, 0x36, 0x34, 0x29, 0x20, 0x41, 0x70, 0x70,
    0x6c, 0x65, 0x57, 0x65, 0x62, 0x4b, 0x69, 0x74,
    0x2f, 0x35, 0x33, 0x37, 0x2e, 0x33, 0x36, 0x20,
    0x28, 0x4b, 0x48, 0x54, 0x4d, 0x4c, 0x2c, 0x20,
    0x6c, 0x69, 0x6b, 0x65, 0x20, 0x47, 0x65, 0x63,
    0x6b, 0x6f, 0x29, 0x20, 0x43, 0x68, 0x72, 0x6f,
    0x6d, 0x65, 0x2f, 0x36, 0x31, 0x2e, 0x30, 0x2e,
    0x33, 0x31, 0x36, 0x33, 0x2e, 0x31, 0x30, 0x30,
    0x20, 0x53, 0x61, 0x66, 0x61, 0x72, 0x69, 0x2f,
    0x35, 0x33, 0x37, 0x2e, 0x33, 0x36, 0x0d, 0x0a,
    0x55, 0x70, 0x67, 0x72, 0x61, 0x64, 0x65, 0x2d,
    0x49, 0x6e, 0x73, 0x65, 0x63, 0x75, 0x72, 0x65,
    0x2d, 0x52, 0x65, 0x71, 0x75, 0x65, 0x73, 0x74,
    0x73, 0x3a, 0x20, 0x31, 0x0d, 0x0a, 0x41, 0x63,
    0x63, 0x65, 0x70, 0x74, 0x3a, 0x20, 0x74, 0x65,
    0x78, 0x74, 0x2f, 0x68, 0x74, 0x6d, 0x6c, 0x2c,
    0x61, 0x70, 0x70, 0x6c, 0x69, 0x63, 0x61, 0x74,
    0x69, 0x6f, 0x6e, 0x2f, 0x78, 0x68, 0x74, 0x6d,
    0x6c, 0x2b, 0x78, 0x6d, 0x6c, 0x2c, 0x61, 0x70,
    0x70, 0x6c, 0x69, 0x63, 0x61, 0x74, 0x69, 0x6f,
    0x6e, 0x2f, 0x78, 0x6d, 0x6c, 0x3b, 0x71, 0x3d,
    0x30, 0x2e, 0x39, 0x2c, 0x69, 0x6d, 0x61, 0x67,
    0x65, 0x2f, 0x77, 0x65, 0x62, 0x70, 0x2c, 0x69,
    0x6d, 0x61, 0x67, 0x65, 0x2f, 0x61, 0x70, 0x6e,
    0x67, 0x2c, 0x2a, 0x2f, 0x2a, 0x3b, 0x71, 0x3d,
    0x30, 0x2e, 0x38, 0x0d, 0x0a, 0x41, 0x63, 0x63,
    0x65, 0x70, 0x74, 0x2d, 0x45, 0x6e, 0x63, 0x6f,
    0x64, 0x69, 0x6e, 0x67, 0x3a, 0x20, 0x67, 0x7a,
    0x69, 0x70, 0x2c, 0x20, 0x64, 0x65, 0x66, 0x6c,
    0x61, 0x74, 0x65, 0x0d, 0x0a, 0x41, 0x63, 0x63,
    0x65, 0x70, 0x74, 0x2d, 0x4c, 0x61, 0x6e, 0x67,
    0x75, 0x61, 0x67, 0x65, 0x3a, 0x20, 0x63, 0x73,
    0x2d, 0x43, 0x5a, 0x2c, 0x63, 0x73, 0x3b, 0x71,
    0x3d, 0x30, 0x2e, 0x38, 0x0d, 0x0a, 0x43, 0x6f,
    0x6f, 0x6b, 0x69, 0x65, 0x3a, 0x20, 0x5f, 0x67,
    0x61, 0x75, 0x67, 0x65, 0x73, 0x5f, 0x75, 0x6e,
    0x69, 0x71, 0x75, 0x65, 0x5f, 0x79, 0x65, 0x61,
    0x72, 0x3d, 0x31, 0x3b, 0x20, 0x5f, 0x67, 0x61,
    0x75, 0x67, 0x65, 0x73, 0x5f, 0x75, 0x6e, 0x69,
    0x71, 0x75, 0x65, 0x3d, 0x31, 0x3b, 0x20, 0x5f,
    0x67, 0x61, 0x75, 0x67, 0x65, 0x73, 0x5f, 0x75,
    0x6e, 0x69, 0x71, 0x75, 0x65, 0x5f, 0x6d, 0x6f,
    0x6e, 0x74, 0x68, 0x3d, 0x31, 0x3b, 0x20, 0x5f,
    0x67, 0x61, 0x75, 0x67, 0x65, 0x73, 0x5f, 0x75,
    0x6e, 0x69, 0x71, 0x75, 0x65, 0x5f, 0x68, 0x6f,
    0x75, 0x72, 0x3d, 0x31, 0x3b, 0x20, 0x5f, 0x67,
    0x61, 0x75, 0x67, 0x65, 0x73, 0x5f, 0x75, 0x6e,
    0x69, 0x71, 0x75, 0x65, 0x5f, 0x64, 0x61, 0x79,
    0x3d, 0x31, 0x0d, 0x0a, 0x0d, 0x0a };

    uint8_t buffer[512];

    int ret = tls->send(header,sizeof(header));
    printf("sending %d bytes returned %d\n",sizeof(header),ret);
    ret = tls->recv(buffer,sizeof(buffer));
    printf("recv returned %d\n",ret);
    if(ret>0)
    	for(uint16_t i = 0; i<ret; i++){
    		printf("%c",buffer[i]);
    	}
    while(1){
    	LD=!LD;
    	Thread::wait(1000);
    }
}





