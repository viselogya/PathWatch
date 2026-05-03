/**
 * @file HookPolicyBroadcaster.cpp
 * @brief Сериализация политики в бинарный кадр и рассылка по активным pipe-соединениям.
 * @project Agent
 */

#include "pch.h"
#include "HookPolicyBroadcaster.hpp"

#include "../CommunicationWithFileSystemHook/PathUtf8.hpp"
#include "../MonitoringPolicy/MonitoringPolicySnapshot.hpp"
#include "../NamedPipeCommunication/PipeServer.h"
#include "../NamedPipeCommunication/PipeConnection.h"

#include <cstring>

HookPolicyBroadcaster::HookPolicyBroadcaster(const std::string& pipeName)
	: m_server(std::make_unique<ipc::transport::PipeServer>(
		pipeName,
		std::bind_front(&HookPolicyBroadcaster::OnHookConnected, this)))
{
}

HookPolicyBroadcaster::~HookPolicyBroadcaster()
{
	Stop();
}

void HookPolicyBroadcaster::Start()
{
	m_server->Start();
}

void HookPolicyBroadcaster::Stop() noexcept
{
	m_server->Stop();

	std::scoped_lock lock(m_connectionsMutex);
	m_connections.clear();
}

void HookPolicyBroadcaster::Push(std::shared_ptr<const agent::policy::MonitoringPolicySnapshot> policy)
{
	if (policy == nullptr)
	{
		return;
	}

	{
		std::scoped_lock lock(m_policyMutex);
		m_lastPolicy = policy;
	}

	const auto frame = Serialize(*policy);

	std::scoped_lock lock(m_connectionsMutex);
	std::erase_if(m_connections, [](const auto& c) { return c->IsAlive() == false; });

	for (auto& conn : m_connections)
	{
		conn->SendFramed(frame.data(), frame.size());
	}
}

void HookPolicyBroadcaster::OnHookConnected(std::shared_ptr<ipc::transport::PipeConnection> connection)
{
	std::shared_ptr<const agent::policy::MonitoringPolicySnapshot> snap;

	{
		std::scoped_lock lock(m_policyMutex);
		snap = m_lastPolicy;
	}

	if (snap != nullptr)
	{
		const auto frame = Serialize(*snap);
		connection->SendFramed(frame.data(), frame.size());
	}

	{
		std::scoped_lock lock(m_connectionsMutex);
		m_connections.push_back(std::move(connection));
	}
}

std::vector<uint8_t> HookPolicyBroadcaster::Serialize(const agent::policy::MonitoringPolicySnapshot& snap)
{
	// Формат кадра (LE): revision, count, для каждого имени — длина UTF-8 и байты без NUL.

	std::vector<std::string> utf8Names;
	utf8Names.reserve(snap.targetProcessNames.size());
	size_t totalBytes = sizeof(uint64_t) + sizeof(uint32_t);

	for (const auto& wname : snap.targetProcessNames)
	{
		auto& u = utf8Names.emplace_back(ipc::pathutf8::WideToUtf8(wname));
		totalBytes += sizeof(uint32_t) + u.size();
	}

	std::vector<uint8_t> buf(totalBytes);
	uint8_t* p = buf.data();

	std::memcpy(p, &snap.revision, sizeof(snap.revision));
	p += sizeof(snap.revision);

	uint32_t count = static_cast<uint32_t>(utf8Names.size());
	std::memcpy(p, &count, sizeof(count));
	p += sizeof(count);

	for (const auto& name : utf8Names)
	{
		uint32_t len = static_cast<uint32_t>(name.size());
		std::memcpy(p, &len, sizeof(len));
		p += sizeof(len);
		std::memcpy(p, name.data(), len);
		p += len;
	}

	return buf;
}
