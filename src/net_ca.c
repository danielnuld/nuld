// Who may speak for retroachievements.org: the TLS context of the one host that gets a password and a token. The chain
// and the host name (net.c) are always checked; there is no way round it, a chain that does not end here is refused.
//
// The roots: what the site uses (Cloudflare's certificates: today Google Trust Services WE6 under GTS Root R4) and the
// ECDSA roots of the other authorities Cloudflare issues from, so that a change of authority does not need a new
// NULD. Only P-384 roots: ps2sdk's wolfSSL is built with SP_INT_BITS 3072 and cannot check the RSA 4096 ones (GTS Root
// R1, ISRG Root X1).
//
// The clock: a PS2 with a dead battery starts in 2000, and every certificate is then "not yet valid". While the clock
// is not set (utc_now() = 0: before NULD was written, so wrong for sure) a certificate's dates are not checked, and
// everything else is: what is given up is only the protection against a stolen key whose certificate has expired. A
// clock that may be right is taken at its word: a date error then refuses the connection and NULD says to check it.
#include <time.h>
#include <wolfssl/options.h>
#include <wolfssl/ssl.h>
#include "net.h"

static const char roots[] =
	// GTS Root R4, until Jun 2036; SHA-256 349dfa4058c5e263123b398ae795573c4e1313c83fe68f93556cd5e8031b3c7d
	"-----BEGIN CERTIFICATE-----\n"
	"MIICCTCCAY6gAwIBAgINAgPlwGjvYxqccpBQUjAKBggqhkjOPQQDAzBHMQswCQYD\n"
	"VQQGEwJVUzEiMCAGA1UEChMZR29vZ2xlIFRydXN0IFNlcnZpY2VzIExMQzEUMBIG\n"
	"A1UEAxMLR1RTIFJvb3QgUjQwHhcNMTYwNjIyMDAwMDAwWhcNMzYwNjIyMDAwMDAw\n"
	"WjBHMQswCQYDVQQGEwJVUzEiMCAGA1UEChMZR29vZ2xlIFRydXN0IFNlcnZpY2Vz\n"
	"IExMQzEUMBIGA1UEAxMLR1RTIFJvb3QgUjQwdjAQBgcqhkjOPQIBBgUrgQQAIgNi\n"
	"AATzdHOnaItgrkO4NcWBMHtLSZ37wWHO5t5GvWvVYRg1rkDdc/eJkTBa6zzuhXyi\n"
	"QHY7qca4R9gq55KRanPpsXI5nymfopjTX15YhmUPoYRlBtHci8nHc8iMai/lxKvR\n"
	"HYqjQjBAMA4GA1UdDwEB/wQEAwIBhjAPBgNVHRMBAf8EBTADAQH/MB0GA1UdDgQW\n"
	"BBSATNbrdP9JNqPV2Py1PsVq8JQdjDAKBggqhkjOPQQDAwNpADBmAjEA6ED/g94D\n"
	"9J+uHXqnLrmvT/aDHQ4thQEd0dlq7A/Cr8deVl5c1RxYIigL9zC2L7F8AjEA8GE8\n"
	"p/SgguMh1YQdc4acLa/KNJvxn7kjNuK8YAOdgLOaVsjh4rsUecrNIdSUtUlD\n"
	"-----END CERTIFICATE-----\n"
	// ISRG Root X2, until Sep 2040; SHA-256 69729b8e15a86efc177a57afb7171dfc64add28c2fca8cf1507e34453ccb1470
	"-----BEGIN CERTIFICATE-----\n"
	"MIICGzCCAaGgAwIBAgIQQdKd0XLq7qeAwSxs6S+HUjAKBggqhkjOPQQDAzBPMQsw\n"
	"CQYDVQQGEwJVUzEpMCcGA1UEChMgSW50ZXJuZXQgU2VjdXJpdHkgUmVzZWFyY2gg\n"
	"R3JvdXAxFTATBgNVBAMTDElTUkcgUm9vdCBYMjAeFw0yMDA5MDQwMDAwMDBaFw00\n"
	"MDA5MTcxNjAwMDBaME8xCzAJBgNVBAYTAlVTMSkwJwYDVQQKEyBJbnRlcm5ldCBT\n"
	"ZWN1cml0eSBSZXNlYXJjaCBHcm91cDEVMBMGA1UEAxMMSVNSRyBSb290IFgyMHYw\n"
	"EAYHKoZIzj0CAQYFK4EEACIDYgAEzZvVn4CDCuwJSvMWSj5cz3es3mcFDR0HttwW\n"
	"+1qLFNvicWDEukWVEYmO6gbf9yoWHKS5xcUy4APgHoIYOIvXRdgKam7mAHf7AlF9\n"
	"ItgKbppbd9/w+kHsOdx1ymgHDB/qo0IwQDAOBgNVHQ8BAf8EBAMCAQYwDwYDVR0T\n"
	"AQH/BAUwAwEB/zAdBgNVHQ4EFgQUfEKWrt5LSDv6kviejM9ti6lyN5UwCgYIKoZI\n"
	"zj0EAwMDaAAwZQIwe3lORlCEwkSHRhtFcP9Ymd70/aTSVaYgLXTWNLxBo1BfASdW\n"
	"tL4ndQavEi51mI38AjEAi/V3bNTIZargCyzuFJ0nN6T5U6VR5CmD1/iQMVtCnwr1\n"
	"/q4AaOeMSQ+2b1tbFfLn\n"
	"-----END CERTIFICATE-----\n"
	// SSL.com TLS ECC Root CA 2022, until Aug 2046; SHA-256 c32ffd9f46f936d16c3673990959434b9ad60aafbb9e7cf33654f144cc1ba143
	"-----BEGIN CERTIFICATE-----\n"
	"MIICOjCCAcCgAwIBAgIQFAP1q/s3ixdAW+JDsqXRxDAKBggqhkjOPQQDAzBOMQsw\n"
	"CQYDVQQGEwJVUzEYMBYGA1UECgwPU1NMIENvcnBvcmF0aW9uMSUwIwYDVQQDDBxT\n"
	"U0wuY29tIFRMUyBFQ0MgUm9vdCBDQSAyMDIyMB4XDTIyMDgyNTE2MzM0OFoXDTQ2\n"
	"MDgxOTE2MzM0N1owTjELMAkGA1UEBhMCVVMxGDAWBgNVBAoMD1NTTCBDb3Jwb3Jh\n"
	"dGlvbjElMCMGA1UEAwwcU1NMLmNvbSBUTFMgRUNDIFJvb3QgQ0EgMjAyMjB2MBAG\n"
	"ByqGSM49AgEGBSuBBAAiA2IABEUpNXP6wrgjzhR9qLFNoFs27iosU8NgCTWyJGYm\n"
	"acCzldZdkkAZDsalE3D07xJRKF3nzL35PIXBz5SQySvOkkJYWWf9lCcQZIxPBLFN\n"
	"SeR7T5v15wj4A4j3p8OSSxlUgaNjMGEwDwYDVR0TAQH/BAUwAwEB/zAfBgNVHSME\n"
	"GDAWgBSJjy+j6CugFFR781a4Jl9nOAuc0DAdBgNVHQ4EFgQUiY8vo+groBRUe/NW\n"
	"uCZfZzgLnNAwDgYDVR0PAQH/BAQDAgGGMAoGCCqGSM49BAMDA2gAMGUCMFXjIlbp\n"
	"15IkWE8elDIPDAI2wv2sdDJO4fscgIijzPvX6yv/N33w7deedWo1dlJF4AIxAMeN\n"
	"b0Igj762TVntd00pxCAgRWSGOlDGxK0tk/UYfXLtqc/ErFc2KAhl3zx5Zn6g6g==\n"
	"-----END CERTIFICATE-----\n";

static int verify(int ok, WOLFSSL_X509_STORE_CTX *s) // called with each error; 1 = go on
{
	return ok || (!utc_now() && (s->error == ASN_BEFORE_DATE_E || s->error == ASN_AFTER_DATE_E ||
	              s->error == WOLFSSL_X509_V_ERR_CERT_NOT_YET_VALID || s->error == WOLFSSL_X509_V_ERR_CERT_HAS_EXPIRED));
}

static time_t now(time_t *t) // wolfSSL's clock: the console's own, not newlib's (utc_now)
{
	time_t v = utc_now();
	return t ? *t = v : v;
}

void *ra_tls(void) // a WOLFSSL_CTX, NULL if it could not be made
{
	static WOLFSSL_CTX *ctx;
	if (ctx) return ctx;
	wolfSSL_Init();
	wc_SetTimeCb(now);
	WOLFSSL_CTX *c = wolfSSL_CTX_new(wolfSSLv23_client_method());
	if (!c) return NULL;
	if (wolfSSL_CTX_load_verify_buffer_ex(c, (const unsigned char *)roots, sizeof(roots) - 1, WOLFSSL_FILETYPE_PEM, 0,
	                                      WOLFSSL_LOAD_FLAG_DATE_ERR_OKAY) != WOLFSSL_SUCCESS)
		return wolfSSL_CTX_free(c), NULL;
	wolfSSL_CTX_SetMinVersion(c, WOLFSSL_TLSV1_2);
	wolfSSL_CTX_set_verify(c, WOLFSSL_VERIFY_PEER, verify);
	return ctx = c;
}
