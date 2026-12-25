#include "logic.h"
int light_decode(const uint8_t bytes[6], struct light_sample *out)
{
	if (!bytes || !out) return INVALID;
	if ((bytes[0] & 0x80) || (bytes[4] & 0x40)) return DEVICE;
	struct light_sample v = {
		((uint32_t)bytes[1] << 2) | (bytes[0] & 3u),
		((uint32_t)bytes[3] << 8) | bytes[2],
		((uint32_t)(bytes[5] & 63u) << 4) | (bytes[4] & 15u)
	};
	*out = v;
	return OK;
}
int motion_decode(const uint8_t bytes[14], struct motion_sample *out)
{
	if (!bytes || !out) return INVALID;
	struct motion_sample v;
	for (unsigned i = 0; i < 7; ++i) {
		uint32_t word = (uint32_t)bytes[i * 2] * 256 + bytes[i * 2 + 1];
		v.raw[i] = word < 32768 ? (int32_t)word : (int32_t)word - 65536;
		if (i < 3) v.x100[i] = v.raw[i] * 100 / 2048;
		else if (i == 3) v.x100[i] = v.raw[i] * 1000 / 3268 + 2500;
		else v.x100[i] = v.raw[i] * 1000 / 164;
	}
	*out = v;
	return OK;
}
int contacts_decode(bool goodix, const uint8_t *bytes, size_t size, unsigned count,
		    unsigned width, unsigned height, struct contacts *out)
{
	unsigned stride = goodix ? 8 : 6;
	if (!out || !width || !height || count > 5 || size < count * stride || (count && !bytes)) return INVALID;
	struct contacts v = {0};
	uint32_t ids = 0;
	for (unsigned i = 0; i < count; ++i) {
		const uint8_t *b = bytes + i * stride;
		unsigned x, y, id;
		if (goodix) { id = b[0] & 15; x = b[1] + b[2] * 256u; y = b[3] + b[4] * 256u; }
		else {
			unsigned event = b[0] >> 6;
			if (event == 1) continue; /* FT抬起事件不交付为有效按点。 */
			if (event == 3) return DEVICE;
			id = b[2] >> 4; x = (b[2] & 15u) * 256 + b[3]; y = (b[0] & 15u) * 256 + b[1];
		}
		if (x >= width || y >= height || (ids & BIT(id))) return DEVICE;
		ids |= BIT(id);
		v.id[v.count] = (uint8_t)id; v.x[v.count] = (uint16_t)x; v.y[v.count] = (uint16_t)y; ++v.count;
	}
	*out = v;
	return OK;
}
