/**
 * @file Injector.h
 * @brief Фоновая очередь целей и инъекция LoadLibraryW в удалённый процесс x64.
 * @project Injector
 */

#pragma once

/**
 * @brief Пара цели и путь к DLL для LoadLibraryW.
 */
struct InjectionInfo
{
	ProcessInfo targetProcessInfo;
	std::wstring dllPath;
};

/**
 * @brief Поток ожидания очереди и выполнения инъекции с синхронизацией по CV.
 */
class Injector
{
public:

	~Injector();

	void Start();

	void Stop() noexcept;

	void AddProcessToInject(const InjectionInfo& injectionInfo);

private:

	void InjectionThread(std::stop_token stopToken);

	void Inject(InjectionInfo&& injectionInfo);

private:

	std::jthread m_injectionThread;
	std::condition_variable m_cv;
	std::mutex m_mutex;
	std::queue<InjectionInfo> m_processesToInject;
};
