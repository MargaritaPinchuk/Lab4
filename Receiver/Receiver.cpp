#include <windows.h>
#include <iostream>
#include <fstream>
#include <string>
#include <cstdlib>
using namespace std;

int main()
{
	string fileName;
	int choice;
	cout << "1 - enter file name from console" << '\n';
	cout << "2 - get file name from environment variable" << '\n';
	cin >> choice;
	if (choice == 1)
	{
		cout << "File name: ";
		cin >> fileName;
	}
	else
	{
		char* buf = nullptr;
		size_t len = 0;
		_dupenv_s(&buf, &len, "Pinchuk");
		if (buf == nullptr)
		{
			cout << "Environment variable Pinchuk not found" << '\n';
			system("pause");
			return 1;
		}
		fileName = buf;
		free(buf);
	}

	int n;
	cout << "Number of records: ";
	cin >> n;

	ofstream out(fileName, ios::binary);
	int tail = 0;
	out.write((char*)&n, sizeof(int));
	out.write((char*)&tail, sizeof(int));
	char empty[20] = { 0 };
	for (int i = 0; i < n; i++)
		out.write(empty, 20);
	out.close();

	int senders;
	cout << "Number of Sender processes: ";
	cin >> senders;

	HANDLE mutex = CreateMutexA(NULL, FALSE, "FileMutex");
	HANDLE emptySem = CreateSemaphoreA(NULL, n, n, "EmptySem");
	HANDLE fullSem = CreateSemaphoreA(NULL, 0, n, "FullSem");
	HANDLE readySem = CreateSemaphoreA(NULL, 0, senders, "ReadySem");

	HANDLE* processes = new HANDLE[senders];
	for (int i = 0; i < senders; i++)
	{
		string cmdLine = "Sender.exe " + fileName;
		STARTUPINFOA si;
		PROCESS_INFORMATION pi;
		ZeroMemory(&si, sizeof(si));
		si.cb = sizeof(si);
		CreateProcessA(NULL, &cmdLine[0], NULL, NULL, FALSE, CREATE_NEW_CONSOLE, NULL, NULL, &si, &pi);
		processes[i] = pi.hProcess;
		CloseHandle(pi.hThread);
	}

	for (int i = 0; i < senders; i++)
		WaitForSingleObject(readySem, INFINITE);
	cout << "All senders are ready" << '\n';

	int head = 0;
	int cmd;
	while (true)
	{
		cout << "1 - read message, 0 - exit: ";
		cin >> cmd;
		if (cmd == 0)
			break;
		WaitForSingleObject(fullSem, INFINITE);
		WaitForSingleObject(mutex, INFINITE);
		ifstream in(fileName, ios::binary);
		char msg[20];
		in.seekg(2 * sizeof(int) + head * 20);
		in.read(msg, 20);
		in.close();
		ReleaseMutex(mutex);
		ReleaseSemaphore(emptySem, 1, NULL);
		head = (head + 1) % n;
		cout << "Message: " << msg << '\n';
	}

	for (int i = 0; i < senders; i++)
		CloseHandle(processes[i]);
	delete[] processes;
	CloseHandle(mutex);
	CloseHandle(emptySem);
	CloseHandle(fullSem);
	CloseHandle(readySem);
	return 0;
}