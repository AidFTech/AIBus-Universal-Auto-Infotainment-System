use std::time::Instant;

pub const MAC_ADDR_LEN: usize = 6;

#[derive(Clone,Copy,PartialEq,Eq)]
pub enum HeadlightState {
	HeadlightStateOff,
	HeadlightStateLow,
	HeadlightStateHigh
}
pub struct Context {
	pub audio_selected: bool, //True if the mirror is selected as the active audio device.
	pub audio_text: bool, //True if audio text handling is allowed.
	pub phone_active: bool, //True if phone mirroring is active.
	pub playing: bool, //True if the phone is playing music.

	pub phone_type: u8, //The phone type, as defined by the dongle.
	pub phone_name: String, //The name of the phone.

	pub mac_addr: [u8;MAC_ADDR_LEN],
	pub mac_set: bool,

	pub song_title: String, //The song title.
	pub artist: String, //The artist name.
	pub album: String, // The album name.
	pub app: String, //The app name.

	pub track_time: i32, //The current song runtime.

	pub night: bool, //True if the system is in night mode.
	pub headlight_state: HeadlightState, //Headlight state.

	pub notification: bool, //True if a notification is active.
	pub phone_mute: bool, //True if audio should be muted for a phone call or other voice event.

	pub phone_req_off: bool, //True if the phone has requested a return to the factory UI.
	pub home_held: bool, //True if "home" was held by the user.

	pub last_connection_change: Instant,

	//Vehicle:
	pub speed_e3: i32, //The vehicle speed times 1000.
	pub make: String,
	pub model: String,
	pub year: String,
	pub vin: String,

	//IMID Parameters:
	pub imid_row_count: u8,
	pub imid_text_len: u8,
	pub imid_native_mirror: bool,

	//Position:
	pub latitude: f64,
	pub longitude: f64,
	pub altitude: i32,

	//Nav screen buttons:
	pub aibt_vertical_toggle: bool, //Vertical toggle options present.
	pub aibt_horizontal_toggle: bool, //Horizontal toggle options present.
	pub aibt_nav_knob: bool, //Nav knob present.
	pub aibt_touchscreen: bool, //Touchscreen present.
	pub aibt_home: bool, //Home button present.
	pub aibt_menu: bool, //Menu button present.
	pub aibt_audio: bool, //Audio button present.
	pub aibt_map: bool, //Nav/map button present.
	pub aibt_phone: bool, //Phone button present.
	pub aibt_pause: bool, //Pause button present.
	pub aibt_function: bool, //Function button present.

	//Devices:
	pub radio_connected: bool,
	pub screen_connected: bool,
	pub bluetooth_connected: bool,
	pub imid_connected: bool,

	//Debug:
	pub debug: String,

	//Bluetooth:
	pub mac_list: Vec<[u8; MAC_ADDR_LEN]>,
	pub phone_mac: Option<[u8; MAC_ADDR_LEN]>,
}

impl Context {
	pub fn new() -> Self {

		return Self {
			audio_selected: false,
			audio_text: false,
			phone_active: true,
			playing: false,

			mac_addr: [0;MAC_ADDR_LEN],
			mac_set: false,

			phone_type: 0,
			phone_name: "".to_string(),

			song_title: "".to_string(),
			artist: "".to_string(),
			album: "".to_string(),
			app: "".to_string(),

			track_time: -1,

			last_connection_change: Instant::now(),

			night: false,
			headlight_state: HeadlightState::HeadlightStateOff,

			notification: false,
			phone_mute: false,

			phone_req_off: false,
			home_held: false,

			latitude: 0.0,
			longitude: 0.0,
			altitude: 0,
			speed_e3: 0,

			make: "".to_string(),
			model: "".to_string(),
			year: "".to_string(),
			vin: "".to_string(),
			
			imid_row_count: 0,
			imid_text_len: 0,
			imid_native_mirror: false,

			aibt_vertical_toggle: false,
			aibt_horizontal_toggle: false,
			aibt_nav_knob: false,
			aibt_touchscreen: false,
			aibt_home: false,
			aibt_menu: false,
			aibt_audio: false,
			aibt_map: false,
			aibt_phone: false,
			aibt_function: false,
			aibt_pause: false,
			
			radio_connected: false,
			screen_connected: false,
			bluetooth_connected: false,
			imid_connected: false,

			debug: "".to_string(),

			mac_list: Vec::new(),
			phone_mac: None,
		};
	}
}
