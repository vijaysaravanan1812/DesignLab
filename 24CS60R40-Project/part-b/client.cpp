#include <iostream>
#include <boost/asio.hpp>
#include <readline/readline.h>
#include <readline/history.h>
#include <csignal>

using namespace std;
using boost::asio::ip::tcp;

#define SERVER_IP "127.0.0.1"
#define SERVER_PORT 8080
#define BUF_SIZE 1024

#define COLOR_RED "\033[31m"
#define COLOR_GREEN "\033[32m"
#define COLOR_YELLOW "\033[33m"
#define COLOR_BLUE "\033[34m"
#define COLOR_RESET "\033[0m"

/**
@file client.cpp
@brief A Redis-like client implementation with terminal interface
*/

volatile sig_atomic_t stop = 0;
tcp::socket *global_socket = nullptr; // Global pointer for cleanup

void signalHandler(int signum)
{
    stop = 1;
    if (global_socket && global_socket->is_open())
    {
        global_socket->close(); // Gracefully close the connection
    }
    cout << COLOR_BLUE << "\nReceived Ctrl+C. Exiting gracefully..." << COLOR_RESET << endl;
    exit(0);
}

/**
@brief Sanitizes server responses by removing non-printable characters
@param response Raw server response string
@return Sanitized string containing only printable ASCII characters
@note Filters characters between ASCII 32-126 (printable range)
*/
//  Function to remove non-printable characters
string sanitizeResponse(const string &response)
{
    string cleanResponse;
    for (char c : response)
    {
        if (c >= 32 && c <= 126) //  Keep only printable ASCII characters
        {
            cleanResponse += c;
        }
    }
    return cleanResponse;
}

/**
@mainpage Redis-Like Client Documentation

@section intro_sec Introduction
This client application provides a terminal interface for communicating with a Redis-like server. 
Features include:
- Colored terminal output
- Command history using readline
- Graceful shutdown handling
- Network communication via Boost.Asio

@section usage_sec Usage 
redis-benchmark -h 127.0.0.1 -p 8080  for benchmarking \n
Server only supprt redis server based inputs \n
@code
./client
> SET key value
> GET key
> DEL key
> exit
@endcode

@subsection features_sub Key Features
- Signal handling for Ctrl+C
- Response sanitization
- Command timing
- Persistent connection management


*/

/**
@brief Main client entry point
@details Handles:
- Signal handler registration
- Network connection setup
- Command input loop
- Server communication
@note Uses Boost.Asio for networking and GNU Readline for input handling
*/
int main()
{
    signal(SIGINT, signalHandler);

    try
    {
        boost::asio::io_service io_service;
        tcp::socket socket(io_service);
        global_socket = &socket;

        cout << COLOR_BLUE << "Connecting to the server..." << COLOR_RESET << endl;
        socket.connect(tcp::endpoint(boost::asio::ip::address::from_string(SERVER_IP), SERVER_PORT));
        cout << COLOR_GREEN << "✅ Connected to the server!" << COLOR_RESET << endl;

        char *input;
        clock_t start, end;
        while (!stop)
        {
            input = readline("User> ");
            if (!input)
                break;
            string command(input);
            free(input);

            // ✅ Trim trailing spaces and newlines
            command.erase(command.find_last_not_of(" \n\r\t") + 1);

            if (command.empty())
                continue;

            add_history(command.c_str());
            if (command == "exit" || command == "quit")
            {
                cout << COLOR_BLUE << "Exiting..." << COLOR_RESET << endl;
                break;
            }

            // ✅ Send command to server
            boost::asio::write(socket, boost::asio::buffer(command + "\n"));

            // ✅ Receive response
            boost::asio::streambuf responseBuffer;
            boost::system::error_code error;
            size_t bytesRead = boost::asio::read_until(socket, responseBuffer, "\n", error);

            if (error == boost::asio::error::eof)
            {
                cout << COLOR_RED << "❌ Server disconnected! Exiting..." << COLOR_RESET << endl;
                break;
            }
            else if (error)
            {
                cerr << COLOR_RED << "Error: " << error.message() << COLOR_RESET << endl;
                break;
            }

            // ✅ Read response and sanitize it
            istream is(&responseBuffer);
            string response;
            getline(is, response);
            response = sanitizeResponse(response); // ✅ Remove unwanted characters

            end = clock();
            cout << COLOR_GREEN << response << COLOR_RESET << endl;
            cout << COLOR_BLUE << "Query executed in: "
                 << ((double)(end - start)) / CLOCKS_PER_SEC
                 << " seconds" << COLOR_RESET << endl;
        }
    }
    catch (exception &e)
    {
        cerr << COLOR_RED << "Error: " << e.what() << COLOR_RESET << endl;
    }

    cout << COLOR_BLUE << "Client exiting..." << COLOR_RESET << endl;
    return 0;
}
