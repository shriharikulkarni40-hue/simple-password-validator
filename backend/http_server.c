/* ==========================================================================
 * http_server.c - Lightweight Cross-Platform HTTP/1.1 API Server
 * ========================================================================== */

#include "http_server.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "json_util.h"
#include "validator.h"

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>
#include <ws2tcpip.h>
typedef SOCKET socket_t;
#define INVALID_SOCK INVALID_SOCKET
#define CLOSE_SOCKET(s) closesocket(s)
#else
#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <unistd.h>
typedef int socket_t;
#define INVALID_SOCK (-1)
#define CLOSE_SOCKET(s) close(s)
#endif

#define MAX_HTTP_HEADER_SIZE 2048
#define MAX_HTTP_BODY_SIZE 1024
#define MAX_HTTP_REQUEST_SIZE (MAX_HTTP_HEADER_SIZE + MAX_HTTP_BODY_SIZE)

/**
 * Case-insensitive substring search (portable across MinGW & POSIX).
 */
static const char *find_header_ci(const char *haystack, const char *needle) {
  size_t needle_len = strlen(needle);
  if (needle_len == 0) {
    return haystack;
  }

  for (const char *p = haystack; *p != '\0'; p++) {
    size_t i = 0;
    while (i < needle_len && p[i] != '\0' &&
           tolower((unsigned char)p[i]) == tolower((unsigned char)needle[i])) {
      i++;
    }
    if (i == needle_len) {
      return p;
    }
  }
  return NULL;
}

/**
 * Sends a complete HTTP response with CORS headers for browser frontend access.
 */
static void send_http_response(socket_t client, int status_code,
                               const char *status_text,
                               const char *content_type, const char *body) {
  char header[512];
  size_t body_len = (body != NULL) ? strlen(body) : 0;

  int header_len = snprintf(
      header, sizeof(header),
      "HTTP/1.1 %d %s\r\n"
      "Content-Type: %s\r\n"
      "Content-Length: %lu\r\n"
      "Access-Control-Allow-Origin: *\r\n"
      "Access-Control-Allow-Methods: GET, POST, OPTIONS\r\n"
      "Access-Control-Allow-Headers: Content-Type\r\n"
      "Access-Control-Max-Age: 86400\r\n"
      "Cache-Control: no-store\r\n"
      "Connection: close\r\n"
      "\r\n",
      status_code, status_text, content_type, (unsigned long)body_len);

  if (header_len > 0) {
    send(client, header, header_len, 0);
  }
  if (body != NULL && body_len > 0) {
    send(client, body, (int)body_len, 0);
  }
}

/**
 * Parses Content-Length from HTTP headers.
 * Returns >= 0 on success, -1 if missing, -2 if malformed/negative.
 */
static long parse_content_length(const char *headers) {
  const char *cl = find_header_ci(headers, "\r\nContent-Length:");
  if (cl == NULL) {
    return -1;
  }

  cl += strlen("\r\nContent-Length:");
  while (*cl == ' ' || *cl == '\t') {
    cl++;
  }
  if (!isdigit((unsigned char)*cl)) {
    return -2;
  }

  char *endptr = NULL;
  long val = strtol(cl, &endptr, 10);
  if (val < 0 || endptr == cl) {
    return -2;
  }
  while (*endptr == ' ' || *endptr == '\t') {
    endptr++;
  }
  if (*endptr != '\r' && *endptr != '\n' && *endptr != '\0') {
    return -2;
  }
  return val;
}

static void handle_client(socket_t client) {
  char request_buf[MAX_HTTP_REQUEST_SIZE + 1];
  char response_buf[1024];
  char error_buf[256];
  char password_buf[MAX_PASSWORD_LENGTH + 2];

  secure_zero_memory(request_buf, sizeof(request_buf));
  secure_zero_memory(password_buf, sizeof(password_buf));

  /* Read until end of HTTP headers (\r\n\r\n) */
  size_t total_read = 0;
  char *header_end = NULL;

  while (total_read < MAX_HTTP_HEADER_SIZE) {
    int bytes = recv(client, request_buf + total_read,
                     (int)(MAX_HTTP_HEADER_SIZE - total_read), 0);
    if (bytes <= 0) {
      break;
    }
    total_read += (size_t)bytes;
    request_buf[total_read] = '\0';

    header_end = strstr(request_buf, "\r\n\r\n");
    if (header_end != NULL) {
      break;
    }
  }

  if (total_read == 0) {
    secure_zero_memory(request_buf, sizeof(request_buf));
    return;
  }

  if (header_end == NULL) {
    json_format_error_response("Malformed or oversized HTTP headers",
                               response_buf, sizeof(response_buf));
    send_http_response(client, 400, "Bad Request", "application/json",
                       response_buf);
    secure_zero_memory(request_buf, sizeof(request_buf));
    return;
  }

  /* Extract request method and target path from the request line */
  char method[16] = {0};
  char path[128] = {0};
  if (sscanf(request_buf, "%15s %127s", method, path) != 2) {
    json_format_error_response("Invalid HTTP request line", response_buf,
                               sizeof(response_buf));
    send_http_response(client, 400, "Bad Request", "application/json",
                       response_buf);
    secure_zero_memory(request_buf, sizeof(request_buf));
    return;
  }

  /* Handle CORS preflight */
  if (strcmp(method, "OPTIONS") == 0) {
    send_http_response(client, 204, "No Content", "text/plain", "");
    printf("[HTTP] %s %s -> 204\n", method, path);
    fflush(stdout);
    secure_zero_memory(request_buf, sizeof(request_buf));
    return;
  }

  /* Health check endpoint */
  if (strcmp(method, "GET") == 0 &&
      (strcmp(path, "/api/health") == 0 || strcmp(path, "/health") == 0)) {
    send_http_response(
        client, 200, "OK", "application/json",
        "{\"status\":\"ok\",\"service\":\"simple-password-validator-c\"}");
    printf("[HTTP] %s %s -> 200\n", method, path);
    fflush(stdout);
    secure_zero_memory(request_buf, sizeof(request_buf));
    return;
  }

  /* Password validation endpoint (/validate and /api/validate) */
  bool is_validate_route =
      (strcmp(path, "/validate") == 0 || strcmp(path, "/api/validate") == 0);

  if (is_validate_route && strcmp(method, "POST") != 0) {
    json_format_error_response("Method not allowed; use POST /validate",
                               response_buf, sizeof(response_buf));
    send_http_response(client, 405, "Method Not Allowed", "application/json",
                       response_buf);
    printf("[HTTP] %s %s -> 405\n", method, path);
    fflush(stdout);
    secure_zero_memory(request_buf, sizeof(request_buf));
    return;
  }

  if (strcmp(method, "POST") == 0 && is_validate_route) {
    /* Temporarily NUL-terminate headers for safe Content-Length scanning */
    char saved_char = header_end[4];
    header_end[4] = '\0';
    long content_length = parse_content_length(request_buf);
    header_end[4] = saved_char;

    if (content_length < 0) {
      json_format_error_response("Valid Content-Length header is required",
                                 response_buf, sizeof(response_buf));
      send_http_response(client, 400, "Bad Request", "application/json",
                         response_buf);
      printf("[HTTP] %s %s -> 400\n", method, path);
      fflush(stdout);
      secure_zero_memory(request_buf, sizeof(request_buf));
      return;
    }

    if (content_length > MAX_HTTP_BODY_SIZE) {
      json_format_error_response("Request payload too large", response_buf,
                                 sizeof(response_buf));
      send_http_response(client, 413, "Payload Too Large", "application/json",
                         response_buf);
      printf("[HTTP] %s %s -> 413\n", method, path);
      fflush(stdout);
      secure_zero_memory(request_buf, sizeof(request_buf));
      return;
    }

    size_t header_bytes = (size_t)((header_end + 4) - request_buf);
    size_t target_total = header_bytes + (size_t)content_length;

    while (total_read < target_total) {
      int bytes = recv(client, request_buf + total_read,
                       (int)(target_total - total_read), 0);
      if (bytes <= 0) {
        break;
      }
      total_read += (size_t)bytes;
    }

    if (total_read < target_total) {
      json_format_error_response("Incomplete request body", response_buf,
                                 sizeof(response_buf));
      send_http_response(client, 400, "Bad Request", "application/json",
                         response_buf);
      printf("[HTTP] %s %s -> 400\n", method, path);
      fflush(stdout);
      secure_zero_memory(request_buf, sizeof(request_buf));
      return;
    }

    request_buf[target_total] = '\0';
    const char *body_ptr = request_buf + header_bytes;

    /* Extract password safely; never store or log it */
    if (!json_extract_password(body_ptr, password_buf, sizeof(password_buf),
                               error_buf, sizeof(error_buf))) {
      secure_zero_memory(password_buf, sizeof(password_buf));
      secure_zero_memory(request_buf, sizeof(request_buf));

      json_format_error_response(error_buf, response_buf, sizeof(response_buf));
      send_http_response(client, 400, "Bad Request", "application/json",
                         response_buf);
      printf("[HTTP] %s %s -> 400\n", method, path);
      fflush(stdout);
      return;
    }

    PasswordValidationResult result = validate_password(password_buf);

    /* Immediately wipe all sensitive buffers after validation */
    secure_zero_memory(password_buf, sizeof(password_buf));
    secure_zero_memory(request_buf, sizeof(request_buf));

    json_format_validation_response(&result, response_buf,
                                    sizeof(response_buf));
    send_http_response(client, 200, "OK", "application/json", response_buf);
    printf("[HTTP] %s %s -> 200\n", method, path);
    fflush(stdout);
    return;
  }

  /* Unknown route */
  json_format_error_response("Endpoint not found", response_buf,
                             sizeof(response_buf));
  send_http_response(client, 404, "Not Found", "application/json",
                     response_buf);
  printf("[HTTP] %s %s -> 404\n", method, path);
  fflush(stdout);
  secure_zero_memory(request_buf, sizeof(request_buf));
}

int start_http_server(int port) {
#ifdef _WIN32
  WSADATA wsa_data;
  if (WSAStartup(MAKEWORD(2, 2), &wsa_data) != 0) {
    fprintf(stderr, "Error: Failed to initialize Winsock\n");
    return 1;
  }
#endif

  socket_t server_sock = socket(AF_INET, SOCK_STREAM, 0);
  if (server_sock == INVALID_SOCK) {
    fprintf(stderr, "Error: Failed to create server socket\n");
#ifdef _WIN32
    WSACleanup();
#endif
    return 1;
  }

  int opt = 1;
  setsockopt(server_sock, SOL_SOCKET, SO_REUSEADDR, (const char *)&opt,
             sizeof(opt));

  struct sockaddr_in addr;
  memset(&addr, 0, sizeof(addr));
  addr.sin_family = AF_INET;
  addr.sin_addr.s_addr = htonl(INADDR_ANY);
  addr.sin_port = htons((unsigned short)port);

  if (bind(server_sock, (struct sockaddr *)&addr, sizeof(addr)) != 0) {
    fprintf(stderr, "Error: Failed to bind to port %d\n", port);
    CLOSE_SOCKET(server_sock);
#ifdef _WIN32
    WSACleanup();
#endif
    return 1;
  }

  if (listen(server_sock, 16) != 0) {
    fprintf(stderr, "Error: Failed to listen on port %d\n", port);
    CLOSE_SOCKET(server_sock);
#ifdef _WIN32
    WSACleanup();
#endif
    return 1;
  }

  printf("Simple Password Validator C Backend listening on http://localhost:%d\n",
         port);
  printf("Endpoints:\n");
  printf("  POST http://localhost:%d/validate\n", port);
  printf("  GET  http://localhost:%d/api/health\n", port);
  fflush(stdout);

  for (;;) {
    socket_t client_sock = accept(server_sock, NULL, NULL);
    if (client_sock == INVALID_SOCK) {
      continue;
    }

    /* Set a 5-second receive timeout per connection */
#ifdef _WIN32
    DWORD timeout_ms = 5000;
    setsockopt(client_sock, SOL_SOCKET, SO_RCVTIMEO, (const char *)&timeout_ms,
               sizeof(timeout_ms));
#else
    struct timeval tv;
    tv.tv_sec = 5;
    tv.tv_usec = 0;
    setsockopt(client_sock, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));
#endif

    handle_client(client_sock);
    CLOSE_SOCKET(client_sock);
  }

  CLOSE_SOCKET(server_sock);
#ifdef _WIN32
  WSACleanup();
#endif
  return 0;
}
