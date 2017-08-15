#if defined(TARGET_BYZANCE_YODAG2) || \
    defined(TARGET_BYZANCE_YODAG3E)

#include "YODA_HTMLParser.h"

char*				HTMLParser::_buffer;
ExtMem*				HTMLParser::_extmem;
struct_config_yoda*	HTMLParser::_config;

string header;
string menu;
string footer;

void HTMLParser::init(ExtMem* extmem) {

	_extmem = extmem;
	_buffer = new char[64];

	// create menu
	menu += "<table cellspacing='10px'><tr>";
	menu += "<th><h2><a href=\"/\">General</a></h2></th>";
	menu += "<th><h2><a href=\"/binmanager\">Bin manager</a></h2></th>";
	menu += "<th><h2><a href=\"/threads\">Threads</a></h2></th>";
	//menu += "<th><h2><a href=\"/devices\">Devices</a></h2></th>";
	menu += "<th><h2><a href=\"/inputs\">Inputs</a></h2></th>";
	menu += "<th><h2><a href=\"/mqtt\">MQTT</a></h2></th>";
	menu += "<th><h2><a href=\"/configurator\">Configurator</a></h2></th>";
	menu += "</tr></table>";

	// create header
	header += "<html><head><title>";
	sprintf(_buffer, "%s", TOSTRING_TARGET(__BUILD_TARGET__));
	header += _buffer;
	header += "</title></head><body>";

	// create footer
	footer += "<br><hr>Copyright Byzance<hr></body></html>";

}

void HTMLParser::init_config(struct_config_yoda* config) {
	_config = config;
}

HttpError_t HTMLParser::parse(char* request, string& response) {

	uint32_t tmp32;

	PARSER_DEBUG("http: received REQUEST = %d bytes from ", request.length());

	/************************************************
	 * ROOT
	 ************************************************/
	if (strcmp(request, HTML_PAGE_HOME) == 0) {

		PARSER_INFO("http: requesting general\n");

		response += header;
		response += "<script>setTimeout(function(){window.location.reload(1);}, 1000);</script>";
		response += menu;

		response += "<h1>General</h1>";

		response += "<div style=\"color:#FF0000\">Note: this page is self-refreshing every second</div>";

		response += "<h2>Miscellaneous</h2>";
		response += "<table cellspacing='10px'>\n";
		response += "<tr><td  width='150px'>Hardware revision</td><td>";
		sprintf(_buffer, "0x%08X", (unsigned int)get_revision());
		response += _buffer;
		response += "</td></tr>";
		response += "<tr><td>Supply voltage</td><td>";
		sprintf(_buffer, "%3.3f (V)", Byzance::supply_voltage());
		response += _buffer;
		response += "</td></tr>";
		response += "<tr><td>mac_address</td><td>";
		char mac_addr[64];
		get_mac_address(mac_addr);
		response+=mac_addr;
		response+="</td></tr>\n";
		response+="<tr><td>full_id</td><td>";
		response+=ByzanceCore::_fullID;
		response+="</td></tr>\n";
		response+="<tr><td>web console</td><td>";
		if(Console::enabled()){
			response += "<div style=\"color:green\">enabled</div>";
		} else {
			response += "<div style=\"color:red\">disabled</div>";
		}
		response+="</td></tr>\n";
		response += "</table>";



		response += "<h2>Time</h2>";
		response += "<table cellspacing='10px'>";

		response += "<tr><td width='150px'>Timestamp</td><td>";
		time_t timestamp = 0;
		time(&timestamp);
		sprintf(_buffer, "%u", (unsigned int)timestamp);
		response += _buffer;
		response += "</td></tr>";

		response += "<tr><td>Uptime</td><td>";
		sprintf(_buffer, "%u", (unsigned int)ByzanceCore::uptime);
		response += _buffer;
		response += "</td></tr>";
		response += "</table>";

		response += "<h2>Restart</h2>";
		response += "<table cellspacing='10px'>";
		response+="<tr><td width='150px'>Pending</td><td>";
		if(ByzanceCore::restart_pending){
			response += "<div style=\"color:green\">true</div>";
		} else {
			response += "<div style=\"color:red\">false</div>";
		}
		response+="</td></tr>";

		response += "<tr><td>counter:</td><td>";
		sprintf(_buffer, "%d\n", (int)ByzanceCore::restart_sec);
		response += _buffer;
		response += "</td></tr>";
		response += "</table>";

		response += footer;

		return HTTP_200_OK;

	/************************************************
	 * BINARY MANAGER
	 ************************************************/
	} else if (strcmp(request, HTML_PAGE_BINMANAGER) == 0) {

		PARSER_INFO("http: requesting binmanager\n");

		response += header;
		response += "<script>setTimeout(function(){window.location.reload(1);}, 1000);</script>";
		response += menu;

		response += "<h1>Binary manager</h1>";

		response += "<div style=\"color:#FF0000\">Note: this page is self-refreshing every second</div>";

		struct_binary	tmp_bin;
		uint8_t			tmp_progress = 0;

		// outer table
		response += "<table cellspacing='5px'><tr><td>";

		// firmware
		BinManager::get_bin_info(BIN_COMPONENT_FIRMWARE, &tmp_bin);
		response += "<h2>Firmware version</h2>\n";
		response += "<table cellspacing='5px'>";
		sprintf(_buffer, "<tr><td>version</td><td>%c%u.%u.%u</td></tr>\n", (char)tmp_bin.version_name, (unsigned int)tmp_bin.version_major, (unsigned int)tmp_bin.version_minor, (unsigned int)tmp_bin.version_patch);
		response += _buffer;
		sprintf(_buffer,"<tr><td>size</td><td>%u</td></tr>\n", (unsigned int)tmp_bin.size);
		response += _buffer;
		sprintf(_buffer,"<tr><td>crc</td><td>0x%08X</td></tr>\n", (unsigned int)tmp_bin.crc);
		response += _buffer;
		sprintf(_buffer,"<tr><td>timestamp</td><td>%u</td></tr>\n", (unsigned int)tmp_bin.timestamp);
		response += _buffer;
		sprintf(_buffer,"<tr><td>build_id</td><td>%s</td></tr>\n", (char*)tmp_bin.build_id);
		response += _buffer;
		sprintf(_buffer,"<tr><td>name</td><td>%s</td></tr>\n", (char*)tmp_bin.name);
		response += _buffer;
		response += "<tr><td>state</td><td>";
		switch(tmp_bin.state){
			case BINSTRUCT_STATE_INVALID:
				response += "<div style=\"color:red\">invalid</div>";
				break;
			case BINSTRUCT_STATE_VALID:
				response += "<div style=\"color:green\">valid</div>";
				break;
			case BINSTRUCT_STATE_ERASING:
				response += "<div style=\"color:orange\">erasing</div>";
				break;
			case BINSTRUCT_STATE_ERASED:
				response += "<div style=\"color:blue\">erased</div>";
				break;
			default:
				response += "<div style=\"color:black\">unknown</div>";
				break;
		}
		response += "</td></tr>\n";
		response += "<tr><td>progress</td><td>";
		BinManager::get_progress(BIN_COMPONENT_FIRMWARE, &tmp_progress);
		sprintf(_buffer, "%d%%", tmp_progress);
		response += _buffer;
		response += "</td></tr>";
		response += "<tr><td>busy</td><td>";
		if(BinManager::is_busy(BIN_COMPONENT_FIRMWARE)){
			response += "<div style=\"color:red\">yes</div>";
		} else {
			response += "<div style=\"color:green\">no</div>";
		}
		response += "</td></tr>";
		response += "</table>\n";

		response += "</td><td>\n";

		// backup
		BinManager::get_bin_info(BIN_COMPONENT_BACKUP, &tmp_bin);
		response += "<h2>Backup version</h2>\n";
		response += "<table cellspacing='5px'>";
		sprintf(_buffer, "<tr><td>version</td><td>%c%u.%u.%u</td></tr>\n", (char)tmp_bin.version_name, (unsigned int)tmp_bin.version_major, (unsigned int)tmp_bin.version_minor, (unsigned int)tmp_bin.version_patch);
		response += _buffer;
		sprintf(_buffer,"<tr><td>size</td><td>%u</td></tr>\n", (unsigned int)tmp_bin.size);
		response += _buffer;
		sprintf(_buffer,"<tr><td>crc</td><td>0x%08X</td></tr>\n", (unsigned int)tmp_bin.crc);
		response += _buffer;
		sprintf(_buffer,"<tr><td>timestamp</td><td>%u</td></tr>\n", (unsigned int)tmp_bin.timestamp);
		response += _buffer;
		sprintf(_buffer,"<tr><td>build_id</td><td>%s</td></tr>\n", (char*)tmp_bin.build_id);
		response += _buffer;
		sprintf(_buffer,"<tr><td>name</td><td>%s</td></tr>\n", (char*)tmp_bin.name);
		response += _buffer;
		response += "<tr><td>state</td><td>";
		switch(tmp_bin.state){
			case BINSTRUCT_STATE_INVALID:
				response += "<div style=\"color:red\">invalid</div>";
				break;
			case BINSTRUCT_STATE_VALID:
				response += "<div style=\"color:green\">valid</div>";
				break;
			case BINSTRUCT_STATE_ERASING:
				response += "<div style=\"color:orange\">erasing</div>";
				break;
			case BINSTRUCT_STATE_ERASED:
				response += "<div style=\"color:blue\">erased</div>";
				break;
			default:
				response += "<div style=\"color:black\">unknown</div>";
				break;
		}
		response += "</td></tr>\n";
		response += "<tr><td>progress</td><td>";
		BinManager::get_progress(BIN_COMPONENT_BACKUP, &tmp_progress);
		sprintf(_buffer, "%d%%", tmp_progress);
		response += _buffer;
		response += "</td></tr>";
		response += "<tr><td>busy</td><td>";
		if(BinManager::is_busy(BIN_COMPONENT_BACKUP)){
			response += "<div style=\"color:red\">yes</div>";
		} else {
			response += "<div style=\"color:green\">no</div>";
		}
		response += "</td></tr>";
		response += "</table>\n";

		response += "</td></tr><tr><td>\n";

		// bootloader
		BinManager::get_bin_info(BIN_COMPONENT_BOOTLOADER, &tmp_bin);
		response += "<h2>Bootloader version</h2>";
		response += "<table cellspacing='5px'>";
		sprintf(_buffer, "<tr><td>version</td><td>%c%u.%u.%u</td></tr>\n", (char)tmp_bin.version_name, (unsigned int)tmp_bin.version_major, (unsigned int)tmp_bin.version_minor, (unsigned int)tmp_bin.version_patch);
		response += _buffer;
		sprintf(_buffer,"<tr><td>size</td><td>%u</td></tr>\n", (unsigned int)tmp_bin.size);
		response += _buffer;
		sprintf(_buffer,"<tr><td>crc</td><td>0x%08X</td></tr>\n", (unsigned int)tmp_bin.crc);
		response += _buffer;
		sprintf(_buffer,"<tr><td>timestamp</td><td>%u</td></tr>\n", (unsigned int)tmp_bin.timestamp);
		response += _buffer;
		sprintf(_buffer,"<tr><td>build_id</td><td>%s</td></tr>\n", (char*)tmp_bin.build_id);
		response += _buffer;
		sprintf(_buffer,"<tr><td>name</td><td>%s</td></tr>\n", (char*)tmp_bin.name);
		response += _buffer;
		response += "<tr><td>state</td><td>";
		switch(tmp_bin.state){
			case BINSTRUCT_STATE_INVALID:
				response += "<div style=\"color:red\">invalid</div>";
				break;
			case BINSTRUCT_STATE_VALID:
				response += "<div style=\"color:green\">valid</div>";
				break;
			case BINSTRUCT_STATE_ERASING:
				response += "<div style=\"color:orange\">erasing</div>";
				break;
			case BINSTRUCT_STATE_ERASED:
				response += "<div style=\"color:blue\">erased</div>";
				break;
			default:
				response += "<div style=\"color:black\">unknown</div>";
				break;
		}
		response += "</td></tr>\n";
		response += "<tr><td>progress</td><td>";
		BinManager::get_progress(BIN_COMPONENT_BOOTLOADER, &tmp_progress);
		sprintf(_buffer, "%d%%", tmp_progress);
		response += _buffer;
		response += "</td></tr>";
		response += "<tr><td>busy</td><td>";
		if(BinManager::is_busy(BIN_COMPONENT_BOOTLOADER)){
			response += "<div style=\"color:red\">yes</div>";
		} else {
			response += "<div style=\"color:green\">no</div>";
		}
		response += "</td></tr>";
		response+="</table>\n";

		response += "</td><td>\n";

		// buffer
		BinManager::get_bin_info(BIN_COMPONENT_BUFFER, &tmp_bin);
		response += "<h2>Buffer version</h2>";
		response += "<table cellspacing='5px'>";
		sprintf(_buffer, "<tr><td>version</td><td>%c%u.%u.%u</td></tr>\n", (char)tmp_bin.version_name, (unsigned int)tmp_bin.version_major, (unsigned int)tmp_bin.version_minor, (unsigned int)tmp_bin.version_patch);
		response += _buffer;
		sprintf(_buffer,"<tr><td>size</td><td>%u</td></tr>\n", (unsigned int)tmp_bin.size);
		response += _buffer;
		sprintf(_buffer,"<tr><td>crc</td><td>0x%08X</td></tr>\n", (unsigned int)tmp_bin.crc);
		response += _buffer;
		sprintf(_buffer,"<tr><td>timestamp</td><td>%u</td></tr>\n", (unsigned int)tmp_bin.timestamp);
		response += _buffer;
		sprintf(_buffer,"<tr><td>build_id</td><td>%s</td></tr>\n", (char*)tmp_bin.build_id);
		response += _buffer;
		sprintf(_buffer,"<tr><td>name</td><td>%s</td></tr>\n", (char*)tmp_bin.name);
		response += _buffer;
		response += "<tr><td>state</td><td>";
		switch(tmp_bin.state){
			case BINSTRUCT_STATE_INVALID:
				response += "<div style=\"color:red\">invalid</div>";
				break;
			case BINSTRUCT_STATE_VALID:
				response += "<div style=\"color:green\">valid</div>";
				break;
			case BINSTRUCT_STATE_ERASING:
				response += "<div style=\"color:orange\">erasing</div>";
				break;
			case BINSTRUCT_STATE_ERASED:
				response += "<div style=\"color:blue\">erased</div>";
				break;
			default:
				response += "<div style=\"color:black\">unknown</div>";
				break;
		}
		response += "</td></tr>\n";
		response += "<tr><td>progress</td><td>";
		BinManager::get_progress(BIN_COMPONENT_BUFFER, &tmp_progress);
		sprintf(_buffer, "%d%%", tmp_progress);
		response += _buffer;
		response += "</td></tr>";
		response += "<tr><td>busy</td><td>";
		if(BinManager::is_busy(BIN_COMPONENT_BUFFER)){
			response += "<div style=\"color:red\">yes</div>";
		} else {
			response += "<div style=\"color:green\">no</div>";
		}
		response += "</td></tr>";
		response += "</table>\n";

		response += "</td></tr></table>\n";

#if defined(TARGET_BYZANCE_YODAG2)
		struct_wifi_module tmp_wifi;
		_extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_WIFI_MODULE, &tmp_wifi, sizeof(struct_wifi_module));

		response+="<h2>WIFI module</h2>";
		response+="<ul>\n";

		response+="<li>mac: ";
		response+=tmp_wifi.mac;
		response+="</li>\n";

		sprintf(_buffer, "<li>firmware: %c%d.%d.%d</li>\n", tmp_wifi.firmware_name, tmp_wifi.firmware_major, tmp_wifi.firmware_minor, tmp_wifi.firmware_patch);
		response+=_buffer;

		sprintf(_buffer, "<li>espid: 0x%08X</li>\n", (unsigned int)tmp_wifi.espid);
		response+=_buffer;

		sprintf(_buffer, "<li>flashid: 0x%08X</li>\n", (unsigned int)tmp_wifi.flashid);
		response+=_buffer;

		sprintf(_buffer, "<li>flashsize: %d (B)</li>\n", (unsigned int)tmp_wifi.flashsize);
		response+=_buffer;

		sprintf(_buffer, "<li>flashspeed: %d (Hz)</li>\n", (unsigned int)tmp_wifi.flashspeed);
		response+=_buffer;

		response += "</ul>\n";
#endif

		response += footer;

		return HTTP_200_OK;

		/************************************************
		 * THREADS
		 ************************************************/
	} else if (strcmp(request, HTML_PAGE_THREADS) == 0) {

		PARSER_INFO("http: requesting threads\n");

		// vyrobim odpoved
		response += header;
		response += "<script>setTimeout(function(){window.location.reload(1);}, 1000);</script>";
		response += menu;
		response += "<h1>Threads</h1>";

		response += "<div style=\"color:#FF0000\">Note: this page is self-refreshing every second</div>";

		/*
		 * CPU load
		 */

		response +="<h2>CPU load</h2>";
		if(ByzanceCore::cpu_load<50){
			// zelená
			response+= "<div style=\"color:#006400; font-size:50px\">";
		} else if (ByzanceCore::cpu_load > 90) {
			// červená
			response+="<div style=\"color:#FF0000; font-size:50px\">";
		} else {
			// oranžová
			response+= "<div style=\"color:#FFA500; font-size:50px\">";
		}

		sprintf(_buffer, "%d %%", ByzanceCore::cpu_load);
		response += _buffer;
		response += "</div>";

#if HTML_SHOW_THREAD_BYZANCE
		/****************************
		 * BYZANCE THREAD
		 ****************************/

		response += "<h2>Byzance thread overview</h2>\n";
		response += "<ul>\n";

		/*
		 * byzance stack size
		 */
		sprintf(_buffer, "<li>stack_size = %d</li>\n", (int) Byzance::get_stack_size());
		response += _buffer;

		/*
		 * byzance free stack
		 */
		// tady jsou rovnitka naopak, protoze cim vic free, tim lip
		tmp32 = (Byzance::get_free_stack() * 100) / Byzance::get_stack_size();
		if (tmp32 < 30) {
			// červená
			sprintf(_buffer, "<li><div style=\"color:#FF0000\">");
		} else if (tmp32 < 70) {
			// oranžová
			sprintf(_buffer, "<li><div style=\"color:#FFA500\">");
		} else {
			// zelená
			sprintf(_buffer, "<li><div style=\"color:#006400\">");
		}
		response += _buffer;
		sprintf(_buffer, "free_stack = %d (%d  %%)</div></li>", (int) Byzance::get_free_stack(), (int) tmp32);
		response += _buffer;

		/*
		 * byzance used stack
		 */
		tmp32 = (Byzance::get_used_stack() * 100) / Byzance::get_stack_size();
		if (tmp32 < 70) {
			// zelená
			sprintf(_buffer, "<li><div style=\"color:#006400\">");
		} else if (tmp32 < 90) {
			// oranžová
			sprintf(_buffer, "<li><div style=\"color:#FFA500\">");
		} else {
			// červená
			sprintf(_buffer, "<li><div style=\"color:#FF0000\">");
		}
		response += _buffer;
		sprintf(_buffer, "used_stack = %d (%d  %%)</div></li>", (int) Byzance::get_used_stack(), (int) tmp32);
		response += _buffer;

		/*
		 * byzance max stack
		 */
		tmp32 = (Byzance::get_max_stack() * 100) / Byzance::get_stack_size();
		if (tmp32 < 70) {
			// zelená
			sprintf(_buffer, "<li><div style=\"color:#006400\">");
		} else if (tmp32 < 90) {
			// oranžová
			sprintf(_buffer, "<li><div style=\"color:#FFA500\">");
		} else {
			// červená
			sprintf(_buffer, "<li><div style=\"color:#FF0000\">");
		}
		response += _buffer;
		sprintf(_buffer, "max_stack = %d (%d  %%)</div></li>", (int) Byzance::get_max_stack(), (int) tmp32);
		response += _buffer;

		response +="<li>state=";
		get_name_state(Byzance::get_state(), _buffer);
		response+=_buffer;
		response+="</li>";

		response+="<li>priority=";
		get_name_priority(Byzance::get_priority(), _buffer);
		response+=_buffer;
		response+="</li>";

		response += "</ul>\n";
#endif

#if HTML_SHOW_THREAD_CLIENT
		/****************************
		 * CLIENT THREAD
		 ****************************/
		response += "<h2>MQTT Client thread overview</h2>\n";
		response += "<ul>\n";

		/*
		 * client stack size
		 */
		sprintf(_buffer, "<li>stack_size = %d</li>\n", (int) ByzanceClient::get_stack_size());
		response += _buffer;

		/*
		 * client free stack
		 */
		// tady jsou rovnitka naopak, protoze cim vic free, tim lip
		tmp32 = (ByzanceClient::get_free_stack() * 100) / ByzanceClient::get_stack_size();
		if (tmp32 < 30) {
			// červená
			sprintf(_buffer, "<li><div style=\"color:#FF0000\">");
		} else if (tmp32 < 70) {
			// oranžová
			sprintf(_buffer, "<li><div style=\"color:#FFA500\">");
		} else {
			// zelená
			sprintf(_buffer, "<li><div style=\"color:#006400\">");
		}
		response += _buffer;
		sprintf(_buffer, "free_stack = %d (%d  %%)</div></li>\n", (int) ByzanceClient::get_free_stack(), (int) tmp32);
		response += _buffer;

		/*
		 * client used stack
		 */
		tmp32 = (ByzanceClient::get_used_stack() * 100) / ByzanceClient::get_stack_size();
		if (tmp32 < 70) {
			// zelená
			sprintf(_buffer, "<li><div style=\"color:#006400\">");
		} else if (tmp32 < 90) {
			// oranžová
			sprintf(_buffer, "<li><div style=\"color:#FFA500\">");
		} else {
			// červená
			sprintf(_buffer, "<li><div style=\"color:#FF0000\">");
		}
		response += _buffer;
		sprintf(_buffer, "used_stack = %d (%d  %%)</div></li>", (int) ByzanceClient::get_used_stack(), (int) tmp32);
		response += _buffer;

		/*
		 * client max stack
		 */
		tmp32 = (ByzanceClient::get_max_stack() * 100) / ByzanceClient::get_stack_size();
		if (tmp32 < 70) {
			// zelená
			sprintf(_buffer, "<li><div style=\"color:#006400\">");
		} else if (tmp32 < 90) {
			// oranžová
			sprintf(_buffer, "<li><div style=\"color:#FFA500\">");
		} else {
			// červená
			sprintf(_buffer, "<li><div style=\"color:#FF0000\">");
		}
		response += _buffer;
		sprintf(_buffer, "max_stack = %d (%d  %%)</div></li>", (int) ByzanceClient::get_max_stack(), (int) tmp32);
		response += _buffer;

		response +="<li>state=";
		get_name_state(ByzanceClient::get_state(), _buffer);
		response+=_buffer;
		response+="</li>";

		response+="<li>priority=";
		get_name_priority(ByzanceClient::get_priority(), _buffer);
		response+=_buffer;
		response+="</li>";

		response += "</ul>\n";
#endif

#if HTML_SHOW_THREAD_LOWPANBR

		/****************************
		 * LOWPANBR THREAD
		 ****************************/

		response += "<h2>LowpanBR thread overview</h2>\n";
		response += "<ul>\n";

		/*
		 * sender stack size
		 */
		sprintf(_buffer, "<li>stack_size = %d</li>\n", (int) LowpanBR::get_stack_size());
		response += _buffer;

		/*
		 * sender free stack
		 */
		// tady jsou rovnitka naopak, protoze cim vic free, tim lip
		tmp32 = (LowpanBR::get_free_stack() * 100) / LowpanBR::get_stack_size();
		if (tmp32 < 30) {
			// červená
			sprintf(_buffer, "<li><div style=\"color:#FF0000\">");
		} else if (tmp32 < 70) {
			// oranžová
			sprintf(_buffer, "<li><div style=\"color:#FFA500\">");
		} else {
			// zelená
			sprintf(_buffer, "<li><div style=\"color:#006400\">");
		}
		response += _buffer;
		sprintf(_buffer, "free_stack = %d (%d  %%)</div></li>\n", (int) LowpanBR::get_free_stack(), (int) tmp32);
		response += _buffer;

		/*
		 * lowpan used stack
		 */
		tmp32 = (LowpanBR::get_used_stack() * 100) / LowpanBR::get_stack_size();
		if (tmp32 < 70) {
			// zelená
			sprintf(_buffer, "<li><div style=\"color:#006400\">");
		} else if (tmp32 < 90) {
			// oranžová
			sprintf(_buffer, "<li><div style=\"color:#FFA500\">");
		} else {
			// červená
			sprintf(_buffer, "<li><div style=\"color:#FF0000\">");
		}
		response += _buffer;
		sprintf(_buffer, "used_stack = %d (%d  %%)</div></li>", (int) LowpanBR::get_used_stack(), (int) tmp32);
		response += _buffer;

		/*
		 * lowpan max stack
		 */
		tmp32 = (LowpanBR::get_max_stack() * 100) / LowpanBR::get_stack_size();
		if (tmp32 < 70) {
			// zelená
			sprintf(_buffer, "<li><div style=\"color:#006400\">");
		} else if (tmp32 < 90) {
			// oranžová
			sprintf(_buffer, "<li><div style=\"color:#FFA500\">");
		} else {
			// červená
			sprintf(_buffer, "<li><div style=\"color:#FF0000\">");
		}
		response += _buffer;
		sprintf(_buffer, "max_stack = %d (%d  %%)</div></li>", (int) LowpanBR::get_max_stack(), (int) tmp32);
		response += _buffer;

		//heap info
		const mem_stat_t* heap_info = LowpanBR::get_heap_info();
		/*
		 * heap size
		 */
		if(heap_info != NULL){
			sprintf(_buffer, "<li>heap_size = %d</li>\n", (int)heap_info->heap_sector_size);
			response += _buffer;
			//used heap
			tmp32 = (heap_info->heap_sector_allocated_bytes * 100) / heap_info->heap_sector_size;
			if (tmp32 < 70) {
				// zelená
				sprintf(_buffer, "<li><div style=\"color:#006400\">");
			} else if (tmp32 < 90) {
				// oranžová
				sprintf(_buffer, "<li><div style=\"color:#FFA500\">");
			} else {
				// červená
				sprintf(_buffer, "<li><div style=\"color:#FF0000\">");
			}
			response += _buffer;
			sprintf(_buffer, "used_heap = %d (%d  %%)</div></li>", (int) heap_info->heap_sector_allocated_bytes, (int) tmp32);
			response += _buffer;
			//used heap
			tmp32 = (heap_info->heap_sector_allocated_bytes_max * 100) / heap_info->heap_sector_size;
			if (tmp32 < 70) {
				// zelená
				sprintf(_buffer, "<li><div style=\"color:#006400\">");
			} else if (tmp32 < 90) {
				// oranžová
				sprintf(_buffer, "<li><div style=\"color:#FFA500\">");
			} else {
				// červená
				sprintf(_buffer, "<li><div style=\"color:#FF0000\">");
			}
			response += _buffer;
			sprintf(_buffer, "max_used_heap = %d (%d  %%)</div></li>", (int) heap_info->heap_sector_allocated_bytes_max, (int) tmp32);
			response += _buffer;
			sprintf(_buffer, "<li>allocation_failed = %d</li>\n", (int)heap_info->heap_alloc_fail_cnt);
			response += _buffer;
			const nat_nwk_statistic_t *nwk_stat = LowpanBR::get_nat_stat();
			sprintf(_buffer, "<li>eth_statistics OK/ERROR = %d/%d</li>\n", nwk_stat->eth_ok,nwk_stat->eth_ok);
			response += _buffer;
			sprintf(_buffer, "<li>lowpan_statistics OK/ERROR = %d/%d</li>\n", nwk_stat->lowpan_ok,nwk_stat->lowpan_fail);
			response += _buffer;
		}


		response +="<li>state=";
		get_name_state(LowpanBR::get_thread_state(), _buffer);
		response+=_buffer;
		response+="</li>";

		response+="<li>priority=";
		get_name_priority(LowpanBR::get_priority(), _buffer);
		response+=_buffer;
		response+="</li>";

		response += "</ul>\n";
#endif

#if HTML_SHOW_THREAD_SENDER
		/****************************
		 * SENDER THREAD
		 ****************************/

		response += "<h2>SENDER thread overview</h2>\n";
		response += "<ul>\n";

		/*
		 * sender stack size
		 */
		sprintf(_buffer, "<li>stack_size = %d</li>\n", (int) Sender::get_stack_size());
		response += _buffer;

		/*
		 * sender free stack
		 */
		// tady jsou rovnitka naopak, protoze cim vic free, tim lip
		tmp32 = (Sender::get_free_stack() * 100) / Sender::get_stack_size();
		if (tmp32 < 30) {
			// červená
			sprintf(_buffer, "<li><div style=\"color:#FF0000\">");
		} else if (tmp32 < 70) {
			// oranžová
			sprintf(_buffer, "<li><div style=\"color:#FFA500\">");
		} else {
			// zelená
			sprintf(_buffer, "<li><div style=\"color:#006400\">");
		}
		response += _buffer;
		sprintf(_buffer, "free_stack = %d (%d  %%)</div></li>\n", (int) Sender::get_free_stack(), (int) tmp32);
		response += _buffer;

		/*
		 * sender used stack
		 */
		tmp32 = (Sender::get_used_stack() * 100) / Sender::get_stack_size();
		if (tmp32 < 70) {
			// zelená
			sprintf(_buffer, "<li><div style=\"color:#006400\">");
		} else if (tmp32 < 90) {
			// oranžová
			sprintf(_buffer, "<li><div style=\"color:#FFA500\">");
		} else {
			// červená
			sprintf(_buffer, "<li><div style=\"color:#FF0000\">");
		}
		response += _buffer;
		sprintf(_buffer, "used_stack = %d (%d  %%)</div></li>", (int) Sender::get_used_stack(), (int) tmp32);
		response += _buffer;

		/*
		 * sender max stack
		 */
		tmp32 = (Sender::get_max_stack() * 100) / Sender::get_stack_size();
		if (tmp32 < 70) {
			// zelená
			sprintf(_buffer, "<li><div style=\"color:#006400\">");
		} else if (tmp32 < 90) {
			// oranžová
			sprintf(_buffer, "<li><div style=\"color:#FFA500\">");
		} else {
			// červená
			sprintf(_buffer, "<li><div style=\"color:#FF0000\">");
		}
		response += _buffer;
		sprintf(_buffer, "max_stack = %d (%d  %%)</div></li>", (int) Sender::get_max_stack(), (int) tmp32);
		response += _buffer;

		response +="<li>state=";
		get_name_state(Sender::get_thread_state(), _buffer);
		response+=_buffer;
		response+="</li>";

		response+="<li>priority=";
		get_name_priority(Sender::get_priority(), _buffer);
		response+=_buffer;
		response+="</li>";

		response += "</ul>\n";
#endif

#if HTML_SHOW_THREAD_HTTP
	/****************************
	 * HTTP SERVER THREAD
	 ****************************/

		response += "<h2>HTTP thread overview</h2>\n";
		response += "<ul>\n";

		/*
		 * server stack size
		 */
		sprintf(_buffer, "<li>stack_size = %d</li>\n", (int) YODAHttpServer::get_stack_size());
		response += _buffer;

		/*
		 * server free stack
		 */
		// tady jsou rovnitka naopak, protoze cim vic free, tim lip
		tmp32 = (YODAHttpServer::get_free_stack() * 100) / YODAHttpServer::get_stack_size();
		if (tmp32 < 30) {
			// červená
			sprintf(_buffer, "<li><div style=\"color:#FF0000\">");
		} else if (tmp32 < 70) {
			// oranžová
			sprintf(_buffer, "<li><div style=\"color:#FFA500\">");
		} else {
			// zelená
			sprintf(_buffer, "<li><div style=\"color:#006400\">");
		}
		response += _buffer;
		sprintf(_buffer, "free_stack = %d (%d  %%)</div></li>\n", (int) YODAHttpServer::get_free_stack(), (int) tmp32);
		response += _buffer;

		/*
		 * server used stack
		 */
		tmp32 = (YODAHttpServer::get_used_stack() * 100) / YODAHttpServer::get_stack_size();
		if (tmp32 < 70) {
			// zelená
			sprintf(_buffer, "<li><div style=\"color:#006400\">");
		} else if (tmp32 < 90) {
			// oranžová
			sprintf(_buffer, "<li><div style=\"color:#FFA500\">");
		} else {
			// červená
			sprintf(_buffer, "<li><div style=\"color:#FF0000\">");
		}
		response += _buffer;
		sprintf(_buffer, "used_stack = %d (%d  %%)</div></li>", (int) YODAHttpServer::get_used_stack(), (int) tmp32);
		response += _buffer;

		/*
		 * server max stack
		 */
		tmp32 = (YODAHttpServer::get_max_stack() * 100) / YODAHttpServer::get_stack_size();
		if (tmp32 < 70) {
			// zelená
			sprintf(_buffer, "<li><div style=\"color:#006400\">");
		} else if (tmp32 < 90) {
			// oranžová
			sprintf(_buffer, "<li><div style=\"color:#FFA500\">");
		} else {
			// červená
			sprintf(_buffer, "<li><div style=\"color:#FF0000\">");
		}
		response += _buffer;
		sprintf(_buffer, "max_stack = %d (%d  %%)</div></li>", (int) YODAHttpServer::get_max_stack(), (int) tmp32);
		response += _buffer;

		response +="<li>state=";
		get_name_state(YODAHttpServer::get_state(), _buffer);
		response+=_buffer;
		response+="</li>";

		response+="<li>priority=";
		get_name_priority(YODAHttpServer::get_priority(), _buffer);
		response+=_buffer;
		response+="</li>";

		response += "</ul>\n";
#endif

#if HTML_SHOW_THREAD_WIFI
	/****************************
	 * WIFI THREAD
	 ****************************/

		response += "<h2>WIFI thread overview</h2>\n";

		if (_netsource == NETSOURCE_WIFI) {

			/*
			 * WIFI communication part
			 */
			response += "<h3>Communication part</h3>\n";
			response += "<ul>\n";

			/*
			 * WIFI communication stack size
			 */
			sprintf(_buffer, "<li>stack_size = %d</li>\n", (int) _wifi->get_stack_size_communication());
			response += _buffer;

			/*
			 * WIFI communication free stack
			 */
			// tady jsou rovnitka naopak, protoze cim vic free, tim lip
			tmp32 = (_wifi->get_free_stack_communication() * 100) / _wifi->get_stack_size_communication();
			if (tmp32 < 30) {
				// červená
				sprintf(_buffer, "<li><div style=\"color:#FF0000\">");
			} else if (tmp32 < 70) {
				// oranžová
				sprintf(_buffer, "<li><div style=\"color:#FFA500\">");
			} else {
				// zelená
				sprintf(_buffer, "<li><div style=\"color:#006400\">");
			}
			response += _buffer;
			sprintf(_buffer, "free_stack = %d (%d  %%)</div></li>\n", (int) _wifi->get_free_stack_communication(), (int) tmp32);
			response += _buffer;

			/*
			 * WIFI communication used stack
			 */
			tmp32 = (_wifi->get_used_stack_communication() * 100) / _wifi->get_stack_size_communication();
			if (tmp32 < 70) {
				// zelená
				sprintf(_buffer, "<li><div style=\"color:#006400\">");
			} else if (tmp32 < 90) {
				// oranžová
				sprintf(_buffer, "<li><div style=\"color:#FFA500\">");
			} else {
				// červená
				sprintf(_buffer, "<li><div style=\"color:#FF0000\">");
			}
			response += _buffer;
			sprintf(_buffer, "used_stack = %d (%d  %%)</div></li>", (int) _wifi->get_used_stack_communication(), (int) tmp32);
			response += _buffer;

			/*
			 * WIFI communication max stack
			 */
			tmp32 = (_wifi->get_max_stack_communication() * 100) / _wifi->get_stack_size_communication();
			if (tmp32 < 70) {
				// zelená
				sprintf(_buffer, "<li><div style=\"color:#006400\">");
			} else if (tmp32 < 90) {
				// oranžová
				sprintf(_buffer, "<li><div style=\"color:#FFA500\">");
			} else {
				// červená
				sprintf(_buffer, "<li><div style=\"color:#FF0000\">");
			}
			response += _buffer;
			sprintf(_buffer, "max_stack = %d (%d  %%)</div></li>", (int) _wifi->get_max_stack_communication(), (int) tmp32);
			response += _buffer;

			response +="<li>state=";
			get_name_state(_wifi->get_state_communication(), _buffer);
			response+=_buffer;
			response+="</li>";

			response+="<li>priority=";
			get_name_priority(_wifi->get_priority_communication(), _buffer);
			response+=_buffer;
			response+="</li>";

			response += "</ul>\n";

			/*
			 * WIFI logic part
			 */
			response += "<h3>Logic part</h3>\n";
			response += "<ul>\n";

			/*
			 * WIFI logic stack size
			 */
			sprintf(_buffer, "<li>stack_size = %d</li>\n", (int) _wifi->get_stack_size_logic());
			response += _buffer;

			/*
			 * WIFI logic free stack
			 */
			// tady jsou rovnitka naopak, protoze cim vic free, tim lip
			tmp32 = (_wifi->get_free_stack_logic() * 100) / _wifi->get_stack_size_logic();
			if (tmp32 < 30) {
				// červená
				sprintf(_buffer, "<li><div style=\"color:#FF0000\">");
			} else if (tmp32 < 70) {
				// oranžová
				sprintf(_buffer, "<li><div style=\"color:#FFA500\">");
			} else {
				// zelená
				sprintf(_buffer, "<li><div style=\"color:#006400\">");
			}
			response += _buffer;
			sprintf(_buffer, "free_stack = %d (%d  %%)</div></li>\n", (int) _wifi->get_free_stack_logic(), (int) tmp32);
			response += _buffer;

			/*
			 * WIFI logic used stack
			 */
			tmp32 = (_wifi->get_used_stack_logic() * 100) / _wifi->get_stack_size_logic();
			if (tmp32 < 70) {
				// zelená
				sprintf(_buffer, "<li><div style=\"color:#006400\">");
			} else if (tmp32 < 90) {
				// oranžová
				sprintf(_buffer, "<li><div style=\"color:#FFA500\">");
			} else {
				// červená
				sprintf(_buffer, "<li><div style=\"color:#FF0000\">");
			}
			response += _buffer;
			sprintf(_buffer, "used_stack = %d (%d  %%)</div></li>", (int) _wifi->get_used_stack_logic(), (int) tmp32);
			response += _buffer;

			/*
			 * WIFI logic max stack
			 */
			tmp32 = (_wifi->get_max_stack_logic() * 100) / _wifi->get_stack_size_logic();
			if (tmp32 < 70) {
				// zelená
				sprintf(_buffer, "<li><div style=\"color:#006400\">");
			} else if (tmp32 < 90) {
				// oranžová
				sprintf(_buffer, "<li><div style=\"color:#FFA500\">");
			} else {
				// červená
				sprintf(_buffer, "<li><div style=\"color:#FF0000\">");
			}
			response += _buffer;
			sprintf(_buffer, "max_stack = %d (%d  %%)</div></li>", (int) _wifi->get_max_stack_logic(), (int) tmp32);
			response += _buffer;

			response +="<li>state=";
			get_name_state(_wifi->get_state_logic(), _buffer);
			response+=_buffer;
			response+="</li>";

			response+="<li>priority=";
			get_name_priority(_wifi->get_priority_logic(), _buffer);
			response+=_buffer;
			response+="</li>";

			response += "</ul>\n";

		} else if (_netsource == NETSOURCE_ETHERNET) {
			response += "available only if wifi is enabled";
		}

#endif /* HTML_SHOW_THREAD_WIFI */

		response += footer;

		return HTTP_200_OK;

	/************************************************
	 * FAVICON
	 ************************************************/
	} else if (strcmp(request, HTML_PAGE_FAVICON) == 0) {

		PARSER_INFO("http: requesting favicon\n");

		return HTTP_404_NOT_FOUND;

	/************************************************
	 * WIFI
	 ************************************************/
	} else if (strcmp(request, HTML_PAGE_WIFI) == 0) {

		PARSER_INFO("http: requesting wifi\n");

		// vyrobim odpoved
		response += header;
		response += menu;
		response += "<h1>Wifi</h1>";

#if defined(TARGET_BYZANCE_YODAG2)

		/*
		 * wifi overview
		 */
		struct_wifi_credentials tmp_credentials;
		_extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_WIFI_CREDENTIALS, &tmp_credentials, sizeof(struct_wifi_credentials));

		response+="<h2>WIFI credentials</h2>\n";
		response+="<ul>\n";
		response+="<li>wifi_ssid=";
		response+=tmp_credentials.ssid;
		response+="</li>\n";
		response+="<li>wifi_password=";
		response+=tmp_credentials.pass;
		response+="</li>\n";
		response+="</ul>\n";

		/*
		 * wifi settings
		 */
		struct_wifi_credentials tmp_credentials;
		_extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_WIFI_CREDENTIALS, &tmp_credentials, sizeof(struct_wifi_credentials));

		response+="<fieldset>";
		response+="<legend>WIFI credentials</legend>";
		response+="<form action=\"/settings-wifi\" method=\"post\">";

		response+="<input type=\"text\" name=\"wifi_ssid\" value=\"";
		response+=tmp_credentials.ssid;
		response+="\"><br>";

		response+="<input type=\"text\" name=\"wifi_pass\" value=\"";
		response+=tmp_credentials.pass;
		response+="\"><br>";

		response += "<br>";
		response += "<input type=\"submit\" value=\"Odeslat\">";
		response += "</form>";
		response += "</fieldset>";

		response += "<br>";
#endif

		response += footer;

		return HTTP_200_OK;

	/************************************************
	 * DEVICES
	 ************************************************/
	} else if (strcmp(request, HTML_PAGE_DEVICES) == 0) {

		PARSER_INFO("http: requesting devices\n");

		// vyrobim odpoved
		response += header;
		response += "<script>setTimeout(function(){window.location.reload(1);}, 1200);</script>";
		response += menu;
		response += "<h1>Devices</h1>";

		PARSER_TRACE("http: ceka se na lock\n");
		if (DevList::lock() == DEVLIST_OK) {

			PARSER_TRACE("http: locked\n");

			uint32_t size = 0;
			int16_t short_id = 0;
			char* full_id = NULL;
			ItfEnum_TypeDef itf = ITF_UNKNOWN;
			bool saved = false;
			StateEnum_TypeDef state = DEV_STATE_UNKNOWN;
			unsigned char timeout_cnt = 0;
			long int time = 0;
			char alias[32];			// todo: dodat #define velikosti



			size = DevList::get_list_length();
			sprintf(_buffer, "<h2>Device list in Yoda (%d/%d)</h2>", (int) size, (int) DevList::get_list_capacity());
			response += _buffer;

			sprintf(_buffer, "<div style=\"font-family: monospace; white-space: pre;\">[##] Short / Full ID                   Interface             State              (State code)</div>");
			response += _buffer;
			for (int i = 0; i < size; i++) {
				// Format radku
				sprintf(_buffer, "<div style=\"font-family: monospace; white-space: pre;\">");
				response += _buffer;

				// Index
				sprintf(_buffer, "[%2d] ", i);
				response += _buffer;

				// Short ID
				if (DevList::get_short_id_at_index(&short_id, i) != DEVLIST_OK) {
					PARSER_ERROR("server: devlist read error\n");
				}
				sprintf(_buffer, "0x%03X   ", short_id);
				response += _buffer;

				// Full ID
				if (DevList::get_full_id_at_index(&full_id, i) != DEVLIST_OK) {
					PARSER_ERROR("server: devlist read error\n");
				}
				sprintf(_buffer, "%s  ", full_id);
				response += _buffer;


				// Interface
				if (DevList::get_itf_at_index(&itf, i) != DEVLIST_OK) {
					PARSER_ERROR("server: devlist read error\n");
				}
				switch (itf) {
					case ITF_UNKNOWN:
						response += "<span style=\"color:#FF0000;\">unknown</span>  ";
						break;
					case ITF_NRF:
						response += "<span style=\"color:#00D000;\">NRF905 </span>  ";
						break;
					case ITF_RS485:
						response += "<span style=\"color:#0000FF;\">RS485  </span>  ";
						break;
					default:
						response += "<span style=\"color:#FF0000;\">error  </span>  ";
				}


				// Saved
				if(DevList::is_saved_at_index(&saved, i) != DEVLIST_OK) {
					PARSER_ERROR("server: devlist read error\n");
				}
				response += "saved=";
				if (saved) {
					response += "<span style=\"color:#00D000;\">true  </span> ";
				} else {
					response += "<span style=\"color:#FF0000;\">false </span> ";
				}


				// State
				if(DevList::get_state_at_index(&state, i) != DEVLIST_OK) {
					PARSER_ERROR("server: devlist read error\n");
				}
				response += "state=";
				switch (state) {
					case DEV_STATE_UNKNOWN:
						response += "<span style=\"color:#FF0000;\">unknown      </span>";
						break;
					case DEV_STATE_DISCONNECTED:
						response += "<span style=\"color:#FF0000;\">disconnected </span>";
						break;
					case DEV_STATE_ADD:
						response += "<span style=\"color:#0000FF;\">add          </span>";
						break;
					case DEV_STATE_ALIVE:
						response += "<span style=\"color:#0000FF;\">alive        </span>";
						break;
					case DEV_STATE_ENUMERATED:
						response += "<span style=\"color:#00D000;\">enumerated   </span>";
						break;
					case DEV_STATE_REMOVE:
						response += "<span style=\"color:#0000FF;\">remove       </span>";
						break;
					case DEV_STATE_TIMEOUT:
						response += "<span style=\"color:#FF0000;\">timeout      </span>";
						break;
					case DEV_STATE_DEAD:
						response += "<span style=\"color:#FF0000;\">dead          </span>";
						break;
					case DEV_STATE_LOST:
						response += "<span style=\"color:#FF0000;\">lost         </span>";
						break;
					default:
						response += "<span style=\"color:#FF0000;\">error        </span>";
				}

				// State jeste ciselne.
				sprintf(_buffer, "(0x%02X) ", state);
				response += _buffer;

				// Activity_cntr
				unsigned char activity_cntr = 0;
				DevList::get_activity_cntr_at_index(&activity_cntr, i);
				sprintf(_buffer, " activity_cntr=%2d", activity_cntr);
				response += _buffer;


				// Timeout_cnt
				if(DevList::get_timeout_cnt(&timeout_cnt, full_id) != DEVLIST_OK) {
					PARSER_ERROR("server: devlist read error\n");
				}
				sprintf(_buffer, " timeout_cnt=%2d", timeout_cnt);
				response += _buffer;

				// Alias
				if (DevList::get_alias(alias, full_id) == DEVLIST_OK) {
					sprintf(_buffer, " alias=<i>%s</i>", alias);
					response += _buffer;
				} else {
					PARSER_ERROR("server: devlist read error\n");
				}

				// Time
				if(DevList::get_time_at_index(&time, i) != DEVLIST_OK) {
					PARSER_ERROR("server: devlist read error\n");
				}
				// mbed time is int (not unsigned int) according to mbed specification
				sprintf(_buffer, "  time=%d", (int) time);
				response += _buffer;


				// Format radku - konec
				sprintf(_buffer, "</div>");
				response += _buffer;
			}


			DevList::unlock();

			/*
			 * Sender temporarily removed from HTTP view
			 * If it will be necessary again, its better to implement it in separate item in menu
			 */
			/*
			sprintf(_buffer, "<h2>Sender status</h2>");
			response += _buffer;

			sprintf(_buffer, "<div style=\"font-family: monospace; white-space: pre;\">");
			response += _buffer;

			response += "<h3>Bus states</h3>";
			// Dratova sbernice
			sprintf(_buffer, "<div>");
			response += _buffer;
			sprintf(_buffer, "RS485  is_ready()=%s    ",  ByzanceCore::_sender->_plus_rs485->is_ready() ? "<span style=\"color:#00D000;\">true  </span>" : "<span style=\"color:#FF0000;\">false</span> ");
			response += _buffer;
			sprintf(_buffer, "plus_state=%d,  ", (int) ByzanceCore::_sender->_plus_rs485->getPlusState());
			response += _buffer;
			sprintf(_buffer, "bin_state=%d,  ", (int) ByzanceCore::_sender->_plus_rs485->getBinState());
			response += _buffer;
			sprintf(_buffer, "enum_state=%d,  ", (int) ByzanceCore::_sender->_plus_rs485->getEnumState());
			response += _buffer;
			sprintf(_buffer, "base is_ready=%s\n", ByzanceCore::_sender->_base_nrf->get_base()->is_ready() ? "<span style=\"color:#00D000;\">true  </span>" : "<span style=\"color:#FF0000;\">false</span> ");
			response += _buffer;
			sprintf(_buffer, "</div>");
			response += _buffer;

			// Bezdratova sbernice
			sprintf(_buffer, "<div>");
			response += _buffer;
			sprintf(_buffer, "NRF905 is_ready()=%s    ",  ByzanceCore::_sender->_plus_nrf->is_ready() ? "<span style=\"color:#00D000;\">true  </span>" : "<span style=\"color:#FF0000;\">false</span> ");
			response += _buffer;
			sprintf(_buffer, "plus_state=%d,  ", (int) ByzanceCore::_sender->_plus_nrf->getPlusState());
			response += _buffer;
			sprintf(_buffer, "bin_state=%d,  ", (int) ByzanceCore::_sender->_plus_nrf->getBinState());
			response += _buffer;
			sprintf(_buffer, "enum_state=%d,  ",(int) ByzanceCore::_sender->_plus_nrf->getEnumState());
			response += _buffer;
			sprintf(_buffer, "base is_ready=%s\n", ByzanceCore::_sender->_base_nrf->get_base()->is_ready() ?"<span style=\"color:#00D000;\">true  </span>" : "<span style=\"color:#FF0000;\">false</span> ");
			response += _buffer;
			sprintf(_buffer, "</div>");
			response += _buffer;


			response += "<h3>Other</h3>";
			// Vypis NRF905 adres
			sprintf(_buffer, "<div>Yoda NRF address:    Rx=0x%08X,    Tx=0x%08X</div></br>", (int) ByzanceCore::_sender->_base_nrf->get_pckt()->get_nrf_rx_address(), (int) ByzanceCore::_sender->_base_nrf->get_pckt()->get_nrf_tx_address());
			response += _buffer;


			// Vypis device manager
			switch(ByzanceCore::_sender->_dev_man.state){
				case DEV_MAN_POWER_UP:
					sprintf(alias, "<span style=\"color:#FFA500;\">POWER_UP</span>");	// oranzova FFA500
					break;
				case DEV_MAN_ACTIVE:
					sprintf(alias, "<span style=\"color:#00D000;\">ACTIVE</span>");	// zelená 006400
					break;
				case DEV_MAN_DISABLE:
					sprintf(alias, "<span style=\"color:#FF0000;\">DISABLE</span>");	// cervena FF0000
					break;
				default:
					sprintf(alias, "<span style=\"color:#FF0000;\">ERROR</span>");	// cervena FF0000
			}

			sprintf(_buffer, "<div>Device manager: state=%s (%d),   sub_state=%d,   sub_state_cntr=%d,   state_backup=%d</div>", alias, (int) ByzanceCore::_sender->_dev_man.state, (int) ByzanceCore::_sender->_dev_man.sub_state, (int) ByzanceCore::_sender->_dev_man.sub_state_cntr, (int) ByzanceCore::_sender->_dev_man.state_backup);
			response += _buffer;

			sprintf(_buffer, "</div>");
			response += _buffer;

			*/

		} else {
			response += "devlist lock error";
			PARSER_TRACE("http: lock error\n");
		}

		response += footer;

		return HTTP_200_OK;

	/************************************************
	 * INPUTS
	 ************************************************/
	} else if (strcmp(request, HTML_PAGE_INPUTS) == 0) {

		PARSER_INFO("http: requesting inputs\n");

		// vyrobim odpoved
		response += header;
		response += menu;
		response += "<h1>Inputs</h1>";
		response += "<h2>Digital</h2>";

		if (ByzanceCore::_digitalInputs->size()) {
			sprintf(_buffer, "There are %d registered digital inputs:\n", ByzanceCore::_digitalInputs->size());
			response += _buffer;
			response += "<ol start=\"0\">";
			for (unsigned int i = 0; i < ByzanceCore::_digitalInputs->size(); i++) {
				sprintf(_buffer, "<li>Digital input: %s, value = %d</li>\n", (*ByzanceCore::_digitalInputs)[i].get_name(),
						(*ByzanceCore::_digitalInputs)[i].get_last_value());
				response += _buffer;
			}
			response += "</ol>";
		} else {
			response += "There are no registered digital inputs";
		}

		response += "<h2>Analog</h2>";
		if (ByzanceCore::_analogInputs->size()) {
			sprintf(_buffer, "There are %d registered analog inputs:\n", ByzanceCore::_analogInputs->size());
			response += _buffer;
			response += "<ol start=\"0\">";
			for (unsigned int i = 0; i < ByzanceCore::_analogInputs->size(); i++) {
				sprintf(_buffer, "<li>Analog input: %s, value = %f</li>\n", (*ByzanceCore::_analogInputs)[i].getName(),
						(*ByzanceCore::_analogInputs)[i].getLastValue());
				response += _buffer;
			}
			response += "</ol>";
		} else {
			response += "There are no registered analog inputs";
		}

		response += "<h2>Message</h2>";
		if (ByzanceCore::_messageInputs->size()) {
			sprintf(_buffer, "There are %d registered message inputs:\n", ByzanceCore::_messageInputs->size());
			response += _buffer;
			response += "<ol start=\"0\">";
			for (unsigned int i = 0; i < ByzanceCore::_messageInputs->size(); i++) {
				sprintf(_buffer, "<li>Message input: %s</li>\n", (*ByzanceCore::_messageInputs)[i].get_name());
				response += _buffer;
			}
			response += "</ol>";
		} else {
			response += "There are no registered message inputs";
		}

		response += footer;

		return HTTP_200_OK;

	/************************************************
	 * MQTT
	 ************************************************/
	} else if (strcmp(request, HTML_PAGE_MQTT) == 0) {

		// vyrobim odpoved
		response += header;
		response += menu;
		response += "<h1>MQTT</h1>";

		/*
		 * overview
		 */

		// load mqtt structure
		struct_mqtt tmp_mqtt;
		_extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_MQTT_NORMAL, &tmp_mqtt, sizeof(struct_mqtt));

		// outer alignment
		response+="<table><tr><td>\n";

		response+="<h2>Normal broker</h2>\n";

		response+="<table cellspacing='10px'>\n";
		response+="<tr><td>normal_mqtt_hostname</td><td>";
		response+=tmp_mqtt.hostname;
		response+="</td></tr>\n";
		response+="<tr><td>normal_mqtt_port</td><td>";
		sprintf(_buffer, "%d", (unsigned int)tmp_mqtt.port);
		response+=_buffer;
		response+="</td></tr>\n";
		response+="<tr><td>normal_mqtt_username</td><td>";
		response+=tmp_mqtt.username;
		response+="</td></tr>\n";
		response+="<tr><td>normal_mqtt_password</td><td>";
		response+=tmp_mqtt.password;
		response+="</td></tr>\n";
		response+="</table>\n";

		// load mqtt structure
		_extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_MQTT_BACKUP, &tmp_mqtt, sizeof(struct_mqtt));

		response+="<h2>Backup broker</h2>\n";
		response+="<table cellspacing='10px'>\n";
		response+="<tr><td>backup_mqtt_hostname</td><td>";
		response+=tmp_mqtt.hostname;
		response+="</td></tr>\n";
		response+="<tr><td>backup_mqtt_port</td><td>";
		sprintf(_buffer, "%d", (unsigned int)tmp_mqtt.port);
		response+=_buffer;
		response+="</td></tr>\n";
		response+="<tr><td>backup_mqtt_username</td><td>";
		response+=tmp_mqtt.username;
		response+="</td></tr>\n";
		response+="<tr><td>backup_mqtt_password</td><td>";
		response+=tmp_mqtt.password;
		response+="</td></tr>\n";
		response+="</table>\n";

		/*
		 * configuration
		 */
		// outer alignment
		response+="</td><td>\n";

		/*
		 * normal broker
		 */
		response += "<fieldset>";
		response += "<legend>Normal broker</legend>";
		response += "<form action=\"/settings-normal-broker\" method=\"post\">";

		// load mqtt structure
		_extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_MQTT_NORMAL, &tmp_mqtt, sizeof(struct_mqtt));

		response+="<input type=\"text\" name=\"normal_broker_hostname\" value=\"";
		response+=tmp_mqtt.hostname;
		response+="\"><br>";

		response+="<input type=\"text\" name=\"normal_broker_port\" value=\"";
		sprintf(_buffer, "%d", (unsigned int)tmp_mqtt.port);
		response+=_buffer;
		response+="\"><br>";

		response+="<input type=\"text\" name=\"normal_broker_username\" value=\"";
		response+=tmp_mqtt.username;
		response+="\"><br>";

		response+="<input type=\"text\" name=\"normal_broker_password\" value=\"";
		response+=tmp_mqtt.password;
		response+="\"><br>";

		response += "<br>";
		response += "<input type=\"submit\" value=\"Odeslat\">";
		response += "</form>";
		response += "</fieldset>";

		response += "<br>";

		/*
		 * backup broker
		 */
		response += "<fieldset>";
		response += "<legend>Backup broker</legend>";
		response += "<form action=\"/settings-backup-broker\" method=\"post\">";

		// load mqtt structure
		_extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_MQTT_BACKUP, &tmp_mqtt, sizeof(struct_mqtt));

		response+="<input type=\"text\" name=\"backup_broker_hostname\" value=\"";
		response+=tmp_mqtt.hostname;
		response+="\"><br>";

		response+="<input type=\"text\" name=\"backup_broker_port\" value=\"";
		sprintf(_buffer, "%d", (int)tmp_mqtt.port);
		response+=_buffer;
		response+="\"><br>";

		response+="<input type=\"text\" name=\"backup_broker_username\" value=\"";
		response+=tmp_mqtt.username;
		response+="\"><br>";

		response+="<input type=\"text\" name=\"backup_broker_password\" value=\"";
		response+=tmp_mqtt.password;
		response+="\"><br>";

		response += "<br>";
		response += "<input type=\"submit\" value=\"Odeslat\">";
		response += "</form>";
		response += "</fieldset>";

		response += "<br>";

		// outer alignment
		response+="</td></tr><table>\n";

	/************************************************
	 * CONFIGURATOR
	 ************************************************/
	} else if (strcmp(request, HTML_PAGE_CONFIGURATOR) == 0) {

		PARSER_INFO("http: requesting configurator\n");

		// vyrobim odpoved
		response += header;
		response += menu;
		response += "<h1>Configurator</h1>";

		// outer alignment
		response+="<table><tr><td>\n";

		response+="<h2>Overview</h2>\n";
		response+="<table cellspacing='10px'>\n";
		response+="<tr><td>flashflag</td><td>";
		sprintf(_buffer, "%d", (int)_config->flashflag);
		response+=_buffer;
		response+="</td></tr>\n";
		response+="<tr><td>autobackup</td><td>";
		sprintf(_buffer, "%d", (int)_config->autobackup);
		response+=_buffer;
		response+="</td></tr>\n";
		response+="<tr><td>wd_enabled</td><td>";
		sprintf(_buffer, "%d", (int)_config->wd_enabled);
		response+=_buffer;
		response+="</td></tr>\n";
		response+="<tr><td>wd_time</td><td>";
		sprintf(_buffer, "%d", (int)_config->wd_time);
		response+=_buffer;
		response+="</td></tr>\n";
		response+="<tr><td>bootloader_report</td><td>";
		sprintf(_buffer, "%d", (int)_config->bootloader_report);
		response+=_buffer;
		response+="</td></tr>\n";
		response+="<tr><td>netsource</td><td>";
		sprintf(_buffer, "%d", (int)_config->netsource);
		response+=_buffer;
		response+="</td></tr>\n";
		response+="<tr><td>configured</td><td>";
		sprintf(_buffer, "%d", (int)_config->configured);
		response+=_buffer;
		response+="</td></tr>\n";
		response+="<tr><td>launched</td><td>";
		sprintf(_buffer, "%d", (int)_config->launched);
		response+=_buffer;
		response+="</td></tr>\n";
		response+="<tr><td>alias</td><td>";
		sprintf(_buffer, "%s", (char*)_config->alias);
		response+=_buffer;
		response+="</td></tr>\n";
		response+="<tr><td>trusted</td><td>";
		sprintf(_buffer, "%d", (int)_config->trusted);
		response+=_buffer;
		response+="</td></tr>\n";
		response+="<tr><td>backuptime</td><td>";
		sprintf(_buffer, "%d", (int)_config->backuptime);
		response+=_buffer;
		response+="</td></tr>\n";
		response+="<tr><td>webview</td><td>";
		sprintf(_buffer, "%d", (int)_config->webview);
		response+=_buffer;
		response+="</td></tr>\n";
		response+="<tr><td>webport</td><td>";
		sprintf(_buffer, "%d", (int)_config->webport);
		response+=_buffer;
		response+="</td></tr>\n";
		response+="<tr><td>timeoffset</td><td>";
		sprintf(_buffer, "%d", (int)_config->timeoffset);
		response+=_buffer;
		response+="</td></tr>\n";
		response+="<tr><td>timesync</td><td>";
		sprintf(_buffer, "%d", (int)_config->timesync);
		response+=_buffer;
		response+="</td></tr>\n";
		response+="<tr><td>lowpanbr</td><td>";
		sprintf(_buffer, "%d", (int)_config->lowpanbr);
		response+=_buffer;
		response+="</td></tr>\n";
		response+="<tr><td>restartbl</td><td>";
		sprintf(_buffer, "%d", (int)_config->restartbl);
		response+=_buffer;
		response+="</td></tr>\n";
		response+="</table>\n";

		// outer alignment
		response+="</td><td>\n";

		/*
		 * CONFIGURATION
		 */
		response+="<fieldset>";
		response+="<legend>Configuration</legend>";
		response+="<form action=\"/settings-other\" method=\"post\">";

		response+="<table>";
		response+="<tr><td>Flashflag</td><td><input type=\"checkbox\" name=\"flashflag\" ";
		if(_config->flashflag){
			response+="checked";
		}
		response += "></td></tr>";

		response+="<tr><td>Autobackup</td><td><input type=\"checkbox\" name=\"autobackup\" ";
		if(_config->autobackup){
			response+="checked";
		}
		response += "></td></tr>";

		response+="<tr><td>WD enabled</td><td><input type=\"checkbox\" name=\"wd_enabled\" ";
		if(_config->wd_enabled){
			response+="checked";
		}
		response += "></td></tr>";

		response+="<tr><td>WD time</td><td><input type=\"text\" name=\"wd_time\" value=\"";
		sprintf(_buffer, "%u", (unsigned int)_config->wd_time);
		response+=_buffer;

		response += "\"></td></tr>";

		response+="<tr><td>Bootloader report</td><td><input type=\"checkbox\" name=\"bootloader_report\" ";
		if(_config->bootloader_report){
			response+="checked";
		}
		response += "></td></tr>";

		response+="<tr><td>Netsource</td><td><input type=\"text\" name=\"netsource\" value=\"";
		sprintf(_buffer, "%u", (unsigned int)_config->netsource);
		response+=_buffer;
		response += "\"></td></tr>";

		response+="<tr><td>Configured</td><td><input type=\"checkbox\" name=\"configured\" ";
		if(_config->configured){
			response+="checked";
		}
		response += "></td></tr>";

		response+="<tr><td>Launched</td><td><input type=\"checkbox\" name=\"launched\" ";
		if(_config->launched){
			response+="checked";
		}
		response += "></td></tr>";

		response+="<tr><td>Alias</td><td><input type=\"text\" name=\"alias\" value=\"";
		response+=_config->alias;
		response += "\"></td></tr>";

		response+="<tr><td>Trusted</td><td><input type=\"checkbox\" name=\"trusted\" ";
		if(_config->trusted){
			response+="checked";
		}
		response += "></td></tr>";

		response+="<tr><td>Backuptime</td><td><input type=\"text\" name=\"backuptime\" value=\"";
		sprintf(_buffer, "%u", (unsigned int)_config->backuptime);
		response+=_buffer;
		response += "\"></td></tr>";

		response+="<tr><td>Webview</td><td><input type=\"checkbox\" name=\"webview\" ";
		if(_config->webview){
			response+="checked";
		}
		response += "></td></tr>";

		response+="<tr><td>Webport</td><td><input type=\"text\" name=\"webport\" value=\"";
		sprintf(_buffer, "%u", (unsigned int)_config->webport);
		response+=_buffer;
		response += "\"></td></tr>";

		response+="<tr><td>Timeoffset</td><td><input type=\"text\" name=\"timeoffset\" value=\"";
		sprintf(_buffer, "%u", (unsigned int)_config->timeoffset);
		response+=_buffer;
		response += "\"></td></tr>";

		response+="<tr><td>Timesync</td><td><input type=\"checkbox\" name=\"timesync\" value=\"";
		if(_config->timesync){
			response+="checked";
		}
		response += "\"></td></tr>";

		response+="<tr><td>Lowpanbr</td><td><input type=\"checkbox\" name=\"lowpanbr\" value=\"";
		if(_config->lowpanbr){
			response+="checked";
		}
		response += "\"></td></tr>";
		response += "</table>";

		response += "<br>";
		response += "<input type=\"submit\" value=\"Odeslat\">";
		response += "</form>";
		response += "</fieldset>";

		// outer alignment
		response+="</td></tr></table>\n";

		/*
		 * CONFIGURATION
		 */
		response+="<fieldset>";
		response+="<legend>Restart</legend>";
		response+="<form action=\"/settings-restart\" method=\"post\">";

		response+="Stay in bootloader <input type=\"checkbox\" name=\"restartbl\" ";
		if(_config->restartbl){
			response+="checked";
		}
		response += "><br>";

		response += "<br>";
		response += "<input type=\"submit\" value=\"Restart\">";
		response += "</form>";
		response += "</fieldset>";

		response += footer;

		return HTTP_200_OK;

	/************************************************
	 * SETTINGS - normal broker
	 ************************************************/
	} else if (strcmp(request, HTML_FORM_NORMAL_BROKER) == 0) {

		PARSER_INFO("http: handling settings-normal-broker form\n");

		// vyrobim odpoved
		response += header;
		response += menu;

		response += "<p>Normal broker is set. <a href=\"/settings\">Back to settings.</a></p>";

		response += footer;

		return HTTP_200_OK;

	/************************************************
	 * SETTINGS - backup broker
	 ************************************************/
	} else if (strcmp(request, HTML_FORM_BACKUP_BROKER) == 0) {

		PARSER_INFO("http: handling settings-backup-broker form\n");

		// vyrobim odpoved
		response += header;
		response += menu;

		response += "<p>Backup broker is set. <a href=\"/settings\">Back to settings.</a></p>";

		response += footer;

		return HTTP_200_OK;

	/************************************************
	 * SETTINGS - wifi form handling
	 ************************************************/
	} else if (strcmp(request, HTML_FORM_WIFI) == 0) {

		PARSER_INFO("http: handling settings-wifi form\n");

		// vyrobim odpoved
		response += header;
		response += menu;

		response += "<p>Wifi is set. <a href=\"/settings\">Back to settings.</a></p>";

		response += footer;

		return HTTP_200_OK;

	/************************************************
	 * SETTINGS - other handling
	 ************************************************/
	} else if (strcmp(request, HTML_FORM_OTHER) == 0) {

		PARSER_INFO("http: handling settings-other form\n");

		// vyrobim odpoved
		response += header;
		response += menu;

		response += "<p>Options are set. <a href=\"/settings\">Back to settings.</a></p>";

		response += footer;

		return HTTP_200_OK;

	/************************************************
	 * SETTINGS - restart
	 ************************************************/
	} else if (strcmp(request, HTML_FORM_RESTART) == 0) {

		PARSER_INFO("http: handling settings-restart form\n");

		// vyrobim odpoved
		response += header;
		response += menu;

		response += "<p>Restart will follow. <a href=\"/settings\">Back to settings.</a></p>";

		response += footer;

		return HTTP_200_OK;

	/************************************************
	 * E404 not found
	 ************************************************/
	} else {

		PARSER_ERROR("http: E404\n");

		// vyrobim odpoved
		response += header;
		response += menu;
		response += "<h1>ERROR 404 - Not Found</h1>";
		response += "Neco je spatne";
		response += footer;

		return HTTP_404_NOT_FOUND;

	}

}

#endif /* TARGETS DEFINED */
