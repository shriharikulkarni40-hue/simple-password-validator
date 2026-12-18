/* ==========================================================================
 * http_server.h - Lightweight Cross-Platform HTTP/1.1 API Server
 *
 * Exposes REST endpoints for the Simple Password Validator frontend:
 *   - GET  /api/health
 *   - POST /validate (and /api/validate alias)
 *   - OPTIONS /validate (CORS preflight)
 * ========================================================================== */

#ifndef HTTP_SERVER_H
#define HTTP_SERVER_H

#define DEFAULT_SERVER_PORT 8080

/**
 * Starts the blocking HTTP server on the given TCP port.
 * Returns 0 on clean shutdown, non-zero on initialization error.
 */
int start_http_server(int port);

#endif /* HTTP_SERVER_H */
