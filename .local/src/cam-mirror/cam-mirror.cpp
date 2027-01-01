#include <cstdint>
#include <uvc_camera.h>

#include <algorithm>
#include <iostream>
#include <map>
#include <string>
#include <vector>

namespace {

bool read_mirror(uvc::UVCCameraExtendController& camera, bool& mirrored) {
	std::map<ExtendFuction, bool> status;
	if (!camera.GetExtendFuncStatus(status)) {
		std::cerr << "Insta360 SDK could not read the camera feature state.\n";
		return false;
	}
	const auto found = status.find(ExtendFuction::Mirror);
	if (found == status.end()) {
		std::cerr << "The camera firmware did not report its mirror state.\n";
		return false;
	}
	mirrored = found->second;
	return true;
}

}  // namespace

int main(int argc, char** argv) {
	const std::string action = argc > 1 ? argv[1] : "toggle";
	if (argc > 2 || (action != "toggle" && action != "on" && action != "off" &&
				  action != "status")) {
		std::cerr << "Usage: cam-mirrorctl [toggle|on|off|status]\n";
		return 2;
	}

	std::vector<UVCCameraInfo> cameras;
	uvc::GetUVCCameraList(cameras);
	const auto found_camera = std::find_if(cameras.begin(), cameras.end(),
		[](const UVCCameraInfo& camera) { return camera.vendor_id == 0x2e1a; });
	if (found_camera == cameras.end()) {
		std::cerr << "No Insta360 Link camera was found.\n";
		return 1;
	}

	uvc::UVCCameraExtendController camera(*found_camera);
	bool mirrored = false;
	if (!read_mirror(camera, mirrored))
		return 1;

	if (action == "status") {
		std::cout << (mirrored ? "Camera output: mirrored" : "Camera output: normal") << '\n';
		return 0;
	}

	const bool requested = action == "toggle" ? !mirrored : action == "on";
	if (requested == mirrored) {
		std::cout << (mirrored ? "Camera output: mirrored" : "Camera output: normal") << '\n';
		return 0;
	}
	if (!camera.EnableExtendFuncWork(ExtendFuction::Mirror, requested)) {
		std::cerr << "The camera rejected the mirror setting.\n";
		return 1;
	}

	if (!read_mirror(camera, mirrored) || mirrored != requested) {
		std::cerr << "The camera did not confirm the requested mirror state.\n";
		return 1;
	}
	std::cout << (mirrored ? "Camera output: mirrored" : "Camera output: normal") << '\n';
	return 0;
}
