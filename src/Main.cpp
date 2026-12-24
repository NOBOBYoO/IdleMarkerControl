#include "Config.hpp"
#include "EventHandlers.hpp"

F4SE_PLUGIN_LOAD(const F4SE::LoadInterface* a_f4se)
{
	const auto configPath =
		std::filesystem::path{ F4SE::ROOT_DIRECTORY_PATH } / F4SE::PLUGINS_DIRECTORY_PATH / "IdleMarkerControl.ini";
	IMC::Config::Get().LoadFromFile(configPath);
	F4SE::Init(a_f4se, { .logLevel = IMC::Config::Get().verboseLogging ? REX::LogLevel::kDebug : REX::LogLevel::kInformation });
	IMC::RegisterEventHandlers();

	REX::LogInformation("IMC: settings from {}", configPath.string());
	return true;
}
