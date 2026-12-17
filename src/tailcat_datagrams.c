// Adapted from vegas-dream-recomp 370e9a3, port/recipe/tailcat_datagrams.c
#ifdef NETPLAY
#include "tailcat_datagrams.h"

#ifdef __ANDROID__
#include <json.h>
#else
#include <json-c/json.h>
#endif
#include <stdlib.h>
#include <string.h>
#include <tailcat.h>

/* An internal tunnel port, not a host UDP port. Keep it the same on both sides
 * so the invite can be the unmodified Tailcat address. */
enum { np_tailcat_port = 28666 };

struct np_tailcat {
    tc_handle peer;
    tc_handle listener;
    tc_handle flow;
    char *invite;
};

static np_tailcat_result result_from_tc(int status) {
    switch (status) {
    case TC_OK:
        return NP_TAILCAT_OK;
    case TC_INVALID_ARGUMENT:
        return NP_TAILCAT_INVALID;
    case TC_TIMEOUT:
        return NP_TAILCAT_TIMEOUT;
    case TC_CLOSED:
    case TC_EOF:
        return NP_TAILCAT_CLOSED;
    default:
        return NP_TAILCAT_FAILED;
    }
}

static int deadline(int timeout_ms, tc_token *token) {
    *token = 0;
    if (timeout_ms <= 0)
        return TC_INVALID_ARGUMENT;
    return tc_token_new((int64_t)timeout_ms * 1000000, token, NULL);
}

static void close_handle(tc_handle handle) {
    if (handle)
        tc_close(handle, NULL);
}

void np_tailcat_close(np_tailcat *session) {
    if (!session)
        return;
    close_handle(session->peer);
    free(session->invite);
    free(session);
}

np_tailcat_result np_tailcat_host(const char *config, int timeout_ms, np_tailcat **out,
                                        const char **invite) {
    *out = NULL;
    *invite = NULL;
    if (tc_abi_version() != 1)
        return NP_TAILCAT_FAILED;
    np_tailcat *session = calloc(1, sizeof(*session));
    char *config_copy = strdup(config ? config : "{}");
    if (!session || !config_copy) {
        free(config_copy);
        free(session);
        return NP_TAILCAT_FAILED;
    }
    tc_token token;
    int status = deadline(timeout_ms, &token);
    if (status == TC_OK)
        status = tc_server_new(config_copy, &session->peer, NULL);
    free(config_copy);
    if (status == TC_OK)
        status = tc_server_listen(session->peer, token, np_tailcat_port, TC_UDP,
                                  &session->listener, NULL);
    char *info = NULL;
    if (status == TC_OK)
        status = tc_info(session->peer, token, &info, NULL);
    close_handle(token);
    if (status == TC_OK) {
        struct json_object *root = json_tokener_parse(info), *field = NULL;
        if (json_object_object_get_ex(root, "address", &field) &&
            json_object_is_type(field, json_type_string))
            session->invite = strdup(json_object_get_string(field));
        json_object_put(root);
        if (!session->invite)
            status = TC_FAILURE;
    }
    tc_free(info);
    if (status != TC_OK) {
        np_tailcat_close(session);
        return result_from_tc(status);
    }
    *invite = session->invite;
    *out = session;
    return NP_TAILCAT_OK;
}

np_tailcat_result np_tailcat_join(const char *invite, int timeout_ms, np_tailcat **out) {
    *out = NULL;
    if (!invite || !*invite)
        return NP_TAILCAT_INVALID;
    if (tc_abi_version() != 1)
        return NP_TAILCAT_FAILED;
    struct json_object *config = json_object_new_object();
    struct json_object *address = json_object_new_string(invite);
    np_tailcat *session = calloc(1, sizeof(*session));
    if (!config || !address || !session ||
        json_object_object_add(config, "address", address) != 0) {
        json_object_put(address);
        json_object_put(config);
        free(session);
        return NP_TAILCAT_FAILED;
    }
    const char *json = json_object_to_json_string_ext(config, JSON_C_TO_STRING_PLAIN);
    /* C ABI takes a non-const pointer even though it only borrows the string. */
    char *config_copy = json ? strdup(json) : NULL;
    json_object_put(config);
    if (!config_copy) {
        free(session);
        return NP_TAILCAT_FAILED;
    }
    tc_token token;
    int status = deadline(timeout_ms, &token);
    if (status == TC_OK)
        status = tc_client_new(config_copy, &session->peer, NULL);
    free(config_copy);
    if (status == TC_OK)
        status =
            tc_client_dial(session->peer, token, np_tailcat_port, TC_UDP, &session->flow, NULL);
    close_handle(token);
    if (status != TC_OK) {
        np_tailcat_close(session);
        return result_from_tc(status);
    }
    *out = session;
    return NP_TAILCAT_OK;
}

np_tailcat_result np_tailcat_accept(np_tailcat *session, int timeout_ms) {
    if (!session || !session->listener || session->flow)
        return NP_TAILCAT_INVALID;
    tc_token token;
    int status = deadline(timeout_ms, &token);
    if (status == TC_OK)
        status = tc_listener_accept(session->listener, token, &session->flow, NULL);
    close_handle(token);
    return result_from_tc(status);
}

np_tailcat_result np_tailcat_send(np_tailcat *session, const void *data, size_t size,
                                        int timeout_ms) {
    if (!session || !session->flow || size > NP_TAILCAT_MAX_DATAGRAM || (!data && size))
        return NP_TAILCAT_INVALID;
    tc_token token;
    size_t sent = 0;
    int status = deadline(timeout_ms, &token);
    if (status == TC_OK)
        status = tc_conn_write(session->flow, token, (void *)data, size, &sent, NULL);
    close_handle(token);
    return result_from_tc(status == TC_OK && sent != size ? TC_FAILURE : status);
}

np_tailcat_result np_tailcat_recv(np_tailcat *session,
                                        uint8_t buffer[NP_TAILCAT_MAX_DATAGRAM], size_t *size,
                                        int timeout_ms) {
    *size = 0;
    if (!session || !session->flow || !buffer)
        return NP_TAILCAT_INVALID;
    tc_token token;
    int status = deadline(timeout_ms, &token);
    if (status == TC_OK)
        status = tc_conn_read(session->flow, token, buffer, NP_TAILCAT_MAX_DATAGRAM, size, NULL);
    close_handle(token);
    return result_from_tc(status);
}

np_tailcat_result np_tailcat_probe(np_tailcat *session, int timeout_ms,
                                         np_tailcat_path *path) {
    if (!session || session->listener)
        return NP_TAILCAT_INVALID;
    char *info = NULL;
    tc_token token;
    int status = deadline(timeout_ms, &token);
    if (status == TC_OK)
        status = tc_client_disco_ping(session->peer, token, &info, NULL);
    close_handle(token);
    if (status == TC_OK) {
        struct json_object *root = json_tokener_parse(info), *field = NULL;
        if (json_object_object_get_ex(root, "endpoint", &field) &&
            json_object_is_type(field, json_type_string) && json_object_get_string_len(field))
            *path = NP_TAILCAT_DIRECT;
        else if (json_object_object_get_ex(root, "derp_region_id", &field) &&
                 json_object_get_int(field) > 0)
            *path = NP_TAILCAT_DERP;
        else
            status = TC_FAILURE;
        json_object_put(root);
    }
    tc_free(info);
    return result_from_tc(status);
}
#endif
