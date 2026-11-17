#include <windows.h>
#include <iostream>
#include <fstream>
#include <string>
using namespace std;

int main(int argc, char* argv[])
{
	string fileName = argv[1];

	HANDLE mutex = OpenMutexA(SYNCHRONIZE, FALSE, "FileMutex");
	HANDLE emptySem = OpenSemaphoreA(SEMAPHORE_ALL_ACCESS, FALSE, "EmptySem");
	HANDLE fullSem = OpenSemaphoreA(SEMAPHORE_ALL_ACCESS, FALSE, "FullSem");
	HANDLE readySem = OpenSemaphoreA(SEMAPHORE_ALL_ACCESS, FALSE, "ReadySem");

	ReleaseSemaphore(readySem, 1, NULL);

	int cmd;
	while (true)
	{
		cout << "1 - send message, 0 - exit: ";
		cin >> cmd;
		if (cmd == 0)
			break;
		cout << "Message (less than 20 symbols): ";
		cin.ignore();
		string s;
		getline(cin, s);
		if (s.size() > 19)
			s = s.substr(0, 19);
		char msg[20] = { 0 };
		for (size_t i = 0; i < s.size(); i++)
			msg[i] = s[i];

		WaitForSingleObject(emptySem, INFINITE);
		WaitForSingleObject(mutex, INFINITE);
		fstream f(fileName, ios::in | ios::out | ios::binary);
		int n, tail;
		f.seekg(0);
		f.read((char*)&n, sizeof(int));
		f.read((char*)&tail, sizeof(int));
		f.seekp(2 * sizeof(int) + tail * 20);
		f.write(msg, 20);
		tail = (tail + 1) % n;
		f.seekp(sizeof(int));
		f.write((char*)&tail, sizeof(int));
		f.close();
		ReleaseMutex(mutex);
		ReleaseSemaphore(fullSem, 1, NULL);
	}

	CloseHandle(mutex);
	CloseHandle(emptySem);
	CloseHandle(fullSem);
	CloseHandle(readySem);
	return 0;
}