// SPDX-License-Identifier: MIT
// Copyright (c) 2026 The RadioFoundry Authors
// The UI's calls for a waiting zone offer (core/ui/ui_svc_zone.c) against a stand-in for the zone share service: the
// serial the UI compares before it acts (ui_svc_zone_offer_serial) is the waiting offer's and 0 with none, the same
// one ui_svc_zone_offer reads; Reject frees only the offer named; a channel read and the import refuse another serial;
// a channel offer goes into the zone the UI passed.
// The record itself, the import and the storage job have their own tests (zoneShareTest, zoneImportTest, storageTest)
#include <stdio.h>
#include <string.h>
#include "ui/ui_svc.h"
#include "ui/ui_app.h"
#include "codeplug/codeplug.h"
#include "codeplug/zone_import.h"
#include "dmr/zone_share_api.h"
#include "dmr/zoneShare.h"
#include "settings/settings.h"
#include "storage/storage.h"
#include "hal_time.h"

static int fails, checks;
#define CHECK(c)	do { checks++; if (!(c)) { fails++; printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #c); } } while (0)

// --- The zone share service: one offer, by its serial ---
static struct {
	bool pending;
	uint32_t serial, src, taken, done_calls;
	uint8_t record[8];
} zs;

bool zone_share_offer(zone_share_offer_t *out, const uint8_t **record)
{
	if (!zs.pending)
		return false;
	if (out != NULL) {
		memset(out, 0, sizeof *out);
		out->serial = zs.serial;
		out->src = zs.src;
		out->length = sizeof zs.record;
	}
	if (record != NULL)
		*record = zs.record;
	return true;
}
void zone_share_offer_take(uint32_t serial) { zs.taken = serial; }
void zone_share_offer_done(uint32_t serial)
{
	zs.done_calls++;
	if (zs.pending && serial == zs.serial)
		zs.pending = false;
}
bool zone_share_send(uint32_t dst, bool group, const uint8_t *record, int length)
{
	(void)dst; (void)group; (void)record; (void)length;
	return true;
}

// --- The record: a zone "Club" of two channels, the second out of band ---
bool zsParse(const uint8_t *data, int length, zsRecord_t *rec)
{
	(void)data; (void)length;
	memset(rec, 0, sizeof *rec);
	rec->channels = 2;
	strcpy(rec->name, "Club");
	return true;
}
bool zsChannelAt(const zsRecord_t *rec, int i, zsChannel_t *ch)
{
	(void)rec;
	memset(ch, 0, sizeof *ch);
	strcpy(ch->name, i == 0 ? "One" : "Two");
	ch->rxHz = i == 0 ? 439000000u : 900000000u;
	return i < 2;
}
bool zone_import_in_band(const zsChannel_t *ch) { return ch->rxHz < 500000000u; }
bool zone_import_unavailable(const zsRecord_t *rec, int i) { (void)rec; (void)i; return false; }
zone_import_status_t zone_import_zone(const uint8_t *data, int length, uint32_t src, settings_zs_import_t *imports,
	zone_import_result_t *r)
{
	(void)data; (void)length; (void)src; (void)imports;
	memset(r, 0, sizeof *r);
	return ZI_OK;
}
static int channel_into = -1;	// the zone a channel import was given
zone_import_status_t zone_import_channel(const uint8_t *data, int length, uint16_t zone, zone_import_result_t *r)
{
	(void)data; (void)length;
	channel_into = zone;
	memset(r, 0, sizeof *r);
	return ZI_OK;
}
int zone_export_zone(uint16_t zone, uint8_t *out, int cap, uint8_t *included)
{
	(void)zone; (void)out; (void)cap; (void)included;
	return 0;
}
int zone_export_channel(uint16_t num, uint8_t *out, int cap) { (void)num; (void)out; (void)cap; return 0; }

// --- The rest of the firmware ---
bool codeplug_contact_find(uint32_t id, bool group, contact_t *out)
{
	(void)group;
	if (id != 9991234u)
		return false;
	memset(out, 0, sizeof *out);
	strcpy(out->name, "Joe");
	return true;
}
bool codeplug_zone(uint16_t i, zone_t *out) { (void)i; (void)out; return false; }
static settings_t settings;
settings_t *settings_begin(void) { return &settings; }
void settings_end(uint32_t now_ms) { (void)now_ms; }
uint32_t hal_millis(void) { return 0; }
static storage_job_fn job_fn;
bool storage_job_busy(void) { return false; }
bool storage_job_post(storage_job_fn fn, void *ctx) { (void)ctx; job_fn = fn; return true; }
static ui_event_t last_ev;
static unsigned events;
bool ui_notify(const ui_event_t *ev) { last_ev = *ev; events++; return true; }

int main(void)
{
	ui_zone_offer_t o;
	ui_zone_offer_ch_t ch;

	// None waits
	CHECK(ui_svc_zone_offer_serial() == 0);
	CHECK(!ui_svc_zone_offer_pending());
	CHECK(!ui_svc_zone_offer(&o));

	// One waits: its serial, the one the full read gives
	zs.pending = true;
	zs.serial = 7;
	zs.src = 9991234u;
	CHECK(ui_svc_zone_offer_serial() == 7);
	CHECK(ui_svc_zone_offer(&o) && o.serial == 7 && o.src == 9991234u);
	CHECK(o.channels == 2 && o.in_band == 1 && strcmp(o.name, "Club") == 0 && strcmp(o.from, "Joe") == 0);

	// A newer one in its place: the serial follows at once, and a channel of the one read is refused
	zs.serial = 8;
	CHECK(ui_svc_zone_offer_serial() == 8);
	CHECK(!ui_svc_zone_offer_channel(7, 0, &ch));
	CHECK(ui_svc_zone_offer_channel(8, 0, &ch) && strcmp(ch.name, "One") == 0 && ch.in_band);
	CHECK(ui_svc_zone_offer_channel(8, 1, &ch) && !ch.in_band);

	// Reject names its offer: the one read before (7) frees nothing, the one waiting goes
	ui_svc_zone_offer_reject(7);
	CHECK(zs.done_calls == 1 && ui_svc_zone_offer_serial() == 8);
	ui_svc_zone_offer_reject(8);
	CHECK(ui_svc_zone_offer_serial() == 0 && !ui_svc_zone_offer_pending());

	// The import of an offer no longer the one waiting ends "The offer is gone" and frees nothing
	zs.pending = true;
	zs.serial = 9;
	zs.done_calls = 0;
	CHECK(ui_svc_zone_offer_import(8, 0) && job_fn != NULL);
	job_fn(NULL);
	CHECK(events == 1 && last_ev.kind == UI_EV_ZONE_IMPORTED && !last_ev.ok);
	CHECK(zs.done_calls == 0 && ui_svc_zone_offer_serial() == 9);
	// The one waiting imports and is freed
	CHECK(ui_svc_zone_offer_import(9, 0));
	job_fn(NULL);
	CHECK(events == 2 && last_ev.ok && zs.taken == 9);
	CHECK(ui_svc_zone_offer_serial() == 0);

	// A channel offer imports into the zone the UI passed (Add to zone's pick), each of three
	for (uint16_t z = 0; z < 3; z++) {
		zs.pending = true;
		zs.serial = 10u + z;
		zs.record[7] = ZS_FLAG_CHANNEL;
		channel_into = -1;
		CHECK(ui_svc_zone_offer_import(10u + z, z));
		job_fn(NULL);
		CHECK(last_ev.ok && channel_into == z);
	}
	zs.record[7] = 0;

	printf("# uiSvcZoneTest %s (%d checks, %d failures)\n", fails ? "FAILED" : "PASSED", checks, fails);
	return fails != 0;
}
