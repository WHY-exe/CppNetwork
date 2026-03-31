#include "Misc/Log.h"
#include <asio/co_spawn.hpp>
#include <asio/detached.hpp>
#include <asio/ip/tcp.hpp>
#include <asio/read.hpp>
#include <asio/thread_pool.hpp>
#include <asio/write.hpp>
#include <chrono>
#include <random>

std::string generateRandomString(int length) {
	constexpr char const* CHARACTERS = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789";

	std::random_device rd;
	std::mt19937	   generator(rd());

	std::uniform_int_distribution<> distribution(0, strlen(CHARACTERS) - 1);

	std::string random_string;
	for (int i = 0; i < length; ++i) {
		random_string += CHARACTERS[distribution(generator)];
	}
	return random_string;
}

asio::awaitable<void> echo() {
	auto executor = co_await asio::this_coro::executor;

	using tcp = asio::ip::tcp;
	try {
		tcp::socket		   sock(executor);
		asio::steady_timer tm(executor);
        co_await sock.async_connect({asio::ip::make_address("127.0.0.1"), 8015}, asio::use_awaitable);
        auto localep = sock.local_endpoint();
		while (true) {
			const std::string strRandom = generateRandomString(24);
			std::string		  strRecieve(24, '\0');
			co_await asio::async_write(sock, asio::buffer(strRandom), asio::use_awaitable);
            LOGI("local ep: {}:{}, write complete", localep.address().to_string(), localep.port());
			co_await asio::async_read(sock, asio::mutable_buffer(&strRecieve[0], 24), asio::use_awaitable);
			if (strRecieve != strRandom) {
                LOGW("local ep: {}:{}, string mismatch, original: {}, revieved: {}", localep.address().to_string(), localep.port(), strRandom, strRecieve);
			} else {
                LOGI("local ep: {}:{}, string matched", localep.address().to_string(), localep.port());
            }
            tm.expires_after(std::chrono::seconds(3));
            co_await tm.async_wait(asio::use_awaitable);
		}

	} catch (const std::exception& e) {
		LOGE("catch exception: {}", e.what());
	} catch (...) {
		LOGE("catch unknown exception");
	}
	co_return;
}

int main() {
	Log::Config logConfig;
	Log::Init(logConfig);

	asio::thread_pool tp;
	for (size_t i = 0; i < 4; i++) {
		asio::co_spawn(tp, echo(), asio::detached);
	}
	tp.join();
	return 0;
}
