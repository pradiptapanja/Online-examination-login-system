#include <arpa/inet.h>
#include <netinet/in.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/socket.h>
#include <unistd.h>

#define BUFFER_SIZE 16384

typedef struct {
    const char *exam_id;
    const char *password;
    const char *name;
    const char *course;
    const char *duration;
} Candidate;

static const Candidate CANDIDATES[] = {
    {"EXM202601", "exam123", "Aarav Sharma", "B.Sc. Computer Science - Paper IV", "90 Minutes"},

    {"EXM202602", "pass456", "Priya Patel", "B.Tech. Data Structures - Final", "120 Minutes"},

    {"EXM202603", "student789", "Rahul Verma", "BCA - Programming Fundamentals", "60 Minutes"},

    {"EXM202604", "student321", "Ananya Singh", "B.Tech. Computer Science - Operating Systems", "90 Minutes"}
};

static const size_t CANDIDATE_COUNT = sizeof(CANDIDATES) / sizeof(CANDIDATES[0]);

static void send_all(int fd, const char *data, size_t len) {
    size_t sent = 0;
    while (sent < len) {
        ssize_t n = write(fd, data + sent, len - sent);
        if (n <= 0) break;
        sent += (size_t)n;
    }
}

static void send_response(int fd, int status, const char *status_text,
                          const char *content_type, const char *body, size_t body_len) {
    char header[512];
    int header_len = snprintf(
        header, sizeof(header),
        "HTTP/1.1 %d %s\r\n"
        "Content-Type: %s\r\n"
        "Content-Length: %zu\r\n"
        "Cache-Control: no-store\r\n"
        "Connection: close\r\n\r\n",
        status, status_text, content_type, body_len
    );
    send_all(fd, header, (size_t)header_len);
    if (body && body_len > 0) {
        send_all(fd, body, body_len);
    }
}

static void send_file(int fd, const char *filename, const char *content_type) {
    FILE *file = fopen(filename, "rb");
    if (!file) {
        const char *msg = "Not Found";
        send_response(fd, 404, "Not Found", "text/plain", msg, strlen(msg));
        return;
    }

    fseek(file, 0, SEEK_END);
    long size = ftell(file);
    fseek(file, 0, SEEK_SET);

    if (size < 0) {
        fclose(file);
        const char *msg = "Internal Server Error";
        send_response(fd, 500, "Internal Server Error", "text/plain", msg, strlen(msg));
        return;
    }

    char *content = malloc((size_t)size + 1);
    if (!content) {
        fclose(file);
        return;
    }

    size_t read_len = fread(content, 1, (size_t)size, file);
    fclose(file);

    send_response(fd, 200, "OK", content_type, content, read_len);
    free(content);
}

static int get_content_length(const char *headers) {
    const char *p = headers;
    while (*p) {
        if (strncasecmp(p, "Content-Length:", 15) == 0) {
            return atoi(p + 15);
        }
        const char *next = strstr(p, "\r\n");
        if (!next) break;
        p = next + 2;
    }
    return 0;
}

static int extract_json_field(const char *json, const char *key, char *out, size_t out_size) {
    char pattern[64];
    snprintf(pattern, sizeof(pattern), "\"%s\"", key);

    const char *pos = strstr(json, pattern);
    if (!pos) return 0;

    pos += strlen(pattern);
    while (*pos == ' ' || *pos == '\t' || *pos == ':') pos++;
    if (*pos != '"') return 0;
    pos++;

    size_t i = 0;
    while (*pos && *pos != '"' && i < out_size - 1) {
        if (*pos == '\\' && *(pos + 1)) pos++;
        out[i++] = *pos++;
    }
    out[i] = '\0';
    return 1;
}

static void handle_login(int fd, const char *body) {
    char exam_id[64] = {0};
    char password[64] = {0};

    if (!extract_json_field(body, "examId", exam_id, sizeof(exam_id)) ||
        !extract_json_field(body, "password", password, sizeof(password))) {
        const char *err = "{\"success\":false,\"message\":\"Candidate ID and password are required.\"}";
        send_response(fd, 400, "Bad Request", "application/json", err, strlen(err));
        return;
    }

    for (size_t i = 0; i < CANDIDATE_COUNT; i++) {
        if (strcmp(exam_id, CANDIDATES[i].exam_id) == 0 &&
            strcmp(password, CANDIDATES[i].password) == 0) {
            char res[512];
            int len = snprintf(
                res, sizeof(res),
                "{\"success\":true,\"examId\":\"%s\",\"name\":\"%s\",\"course\":\"%s\",\"duration\":\"%s\"}",
                CANDIDATES[i].exam_id, CANDIDATES[i].name,
                CANDIDATES[i].course, CANDIDATES[i].duration
            );
            send_response(fd, 200, "OK", "application/json", res, (size_t)len);
            return;
        }
    }

    const char *unauth = "{\"success\":false,\"message\":\"Invalid Candidate ID or password.\"}";
    send_response(fd, 401, "Unauthorized", "application/json", unauth, strlen(unauth));
}

static void handle_client(int client_fd) {
    char buffer[BUFFER_SIZE];
    size_t total_read = 0;
    char *header_end = NULL;
    int content_length = 0;

    while (total_read < BUFFER_SIZE - 1) {
        ssize_t n = read(client_fd, buffer + total_read, BUFFER_SIZE - 1 - total_read);
        if (n <= 0) break;
        total_read += (size_t)n;
        buffer[total_read] = '\0';

        if (!header_end) {
            header_end = strstr(buffer, "\r\n\r\n");
            if (header_end) {
                content_length = get_content_length(buffer);
            }
        }

        if (header_end) {
            size_t body_received = total_read - (size_t)((header_end + 4) - buffer);
            if ((int)body_received >= content_length) break;
        }
    }

    if (total_read == 0) return;

    char method[16] = {0};
    char path[256] = {0};
    sscanf(buffer, "%15s %255s", method, path);

    if (strcmp(method, "GET") == 0) {
        if (strcmp(path, "/") == 0 || strcmp(path, "/index.html") == 0) {
            send_file(client_fd, "index.html", "text/html; charset=utf-8");
        } else if (strcmp(path, "/style.css") == 0) {
            send_file(client_fd, "style.css", "text/css; charset=utf-8");
        } else if (strcmp(path, "/script.js") == 0) {
            send_file(client_fd, "script.js", "application/javascript; charset=utf-8");
        } else if (strcmp(path, "/health") == 0) {
            const char *ok = "{\"status\":\"ok\"}";
            send_response(client_fd, 200, "OK", "application/json", ok, strlen(ok));
        } else {
            const char *msg = "Not Found";
            send_response(client_fd, 404, "Not Found", "text/plain", msg, strlen(msg));
        }
    } else if (strcmp(method, "POST") == 0 && strcmp(path, "/api/login") == 0) {
        const char *body = header_end ? (header_end + 4) : "";
        handle_login(client_fd, body);
    } else {
        const char *msg = "Method Not Allowed";
        send_response(client_fd, 405, "Method Not Allowed", "text/plain", msg, strlen(msg));
    }
}

int main(void) {
    setvbuf(stdout, NULL, _IONBF, 0);
    signal(SIGPIPE, SIG_IGN);

    const char *port_env = getenv("PORT");
    int port = port_env ? atoi(port_env) : 8080;

    int server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd < 0) {
        perror("socket");
        return 1;
    }

    int opt = 1;
    setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    struct sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons((uint16_t)port);

    if (bind(server_fd, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
        perror("bind");
        close(server_fd);
        return 1;
    }

    if (listen(server_fd, 32) < 0) {
        perror("listen");
        close(server_fd);
        return 1;
    }

    printf("Online Examination Server running on port %d\n", port);

    while (1) {
        int client_fd = accept(server_fd, NULL, NULL);
        if (client_fd < 0) continue;
        handle_client(client_fd);
        close(client_fd);
    }

    close(server_fd);
    return 0;
}
