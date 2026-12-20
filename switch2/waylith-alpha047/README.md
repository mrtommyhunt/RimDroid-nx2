# Alpha047 for Kaihen

Copy the update NRO and fixture folder to sd:/switch/. Keep the Alpha030 game and Alpha022 runtime. Press X first. The older R + X comparison is still available.

Alpha047 retains the Alpha046 caller checks and adapts the verified System.Console.CancelKeyPress add method in memory. It keeps delegate bookkeeping and synchronization, omitting the two native signal registrations. Ctrl+C events from POSIX signals will not be delivered. The matching removal body already tolerates null registration fields and remains unchanged.

Check the startup journal for Alpha047 markers. Review private paths before sharing. JIT references do not confirm execution, and hardware startup remains unverified. See LICENSES/stb.txt.