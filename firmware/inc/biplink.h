#ifndef BIPLINK_H
#define BIPLINK_H

#include <stdbool.h>
#include <stdint.h>

/*
 * The GATT services the stock firmware offers and the BipLink app looks for before it does
 * anything (it treats a device without them as a firmware that needs an update by computer):
 *
 *   0x180A Device Information   manufacturer, model, serial, firmware / hardware / software revision
 *   0x180F Battery              level in percent, read + notify
 *   0xFFE0 "FlightData"         0xFFE1: NMEA text for flight apps and the BipWatch app: $LK8EX1 and $LXWP0
 *                               up to 10 times a second, the GNSS module's GGA and RMC once a second
 *                               with a 3D fix; each line cut to the connection's packet length
 *   0x570D "FileTransfer"       0x0200: the stock's binary file transfer protocol (requests written
 *                               without response, answers notified; see biplink.c)
 *
 * The firmware revision string has the stock's form "YYYY-MM-DD:hash"; the app compares the date
 * with its catalogue and offers the stock firmware when the device is older. Reporting a date past
 * the latest stock release keeps it quiet; a stock update over BipLink would replace this firmware.
 * The stock's own version in the configuration is reported instead when its date is later.
 */
#define BIPLINK_FIRMWARE_VERSION "2026-12-01:2061b56a"
#define BIPLINK_AUTH_WINDOW_MS   60000U /* the pilot has this long to confirm a new app by a button press */
#define BIPLINK_SECRET_MAX       8U     /* an app's or configurator's secret: up to 8 characters */

/* Adds the services to the GATT table; call once after the file service. */
bool biplink_add_services(void);
/* A new connection: the Device Information values that change (config file time) are refreshed. */
void biplink_on_connect(void);
void biplink_on_disconnect(void);
/* The last link is gone: unsent NMEA text is dropped. */
void biplink_nmea_reset(void);
/* A write to one of the characteristics; true when handled. */
bool biplink_on_attribute_modified(uint16_t attr_handle, const uint8_t *data, uint16_t len);
/* The firmware version in the stock's form: for the app, and for the IGC header. */
const char *biplink_firmware_version(void);
/* The attribute handle of FFE1's client configuration (0 before biplink_add_services). */
uint16_t biplink_nmea_cccd(void);
/* Once per BLE task loop while connected: file streaming, NMEA and battery notifications. mtu: the smallest
 * ATT MTU of the links; subscribed: a link switched FFE1's notifications on; transfer: the configurator's file
 * service is moving a file (the NMEA lines give way). */
void biplink_tick(uint16_t mtu, bool subscribed, bool transfer);
/* NMEA text waits for the stack's buffers: the BLE task should come back soon. */
bool biplink_nmea_pending(void);
/* A file is being streamed: the BLE task should loop quickly. */
bool biplink_busy(void);
/* True once after the app uploaded a new configuration file (config.new.ultrabip). */
bool biplink_take_config_update(void);

/*
 * Authorisation by button press, shared by the app and the configurator's file service (ble.c): a client
 * presents a secret it made up once; a known one is accepted at once, a new one waits for a short button
 * press within BIPLINK_AUTH_WINDOW_MS and is then remembered in biplink_secrets_string (for this session
 * only when that list is full). A new request replaces one still waiting.
 */
void biplink_auth_request(const char *secret, bool for_app);
/* A request waits for the button. */
bool biplink_auth_pending(void);
/* The button press: the secret is stored, the client may go on. */
void biplink_auth_confirm(void);
/* The secret is in the stored list, or was confirmed in this session. */
bool biplink_secret_accepted(const char *secret);

#endif
