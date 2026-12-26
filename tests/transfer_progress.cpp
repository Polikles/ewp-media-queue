#include "../ytdlp-interface/transfer_progress.hpp"
#include <cassert>

int main()
{
	transfer_progress::tracker transfer;
	auto feed = [&](std::string line)
	{
		assert(transfer.update(line));
		return line;
	};
	assert(feed("[ewp-plan][{\"format_id\":\"137\",\"filesize_approx\":8700000000},"
		"{\"format_id\":\"140\",\"filesize\":40000000}]\n").empty());
	assert(feed("[ewp-transfer]\"137\"\t1900000000\tNA\t1024\tdownloading\t  0.1% of ...\n") ==
		"[download]   0.1% of ...\n");
	assert(transfer.total() == 1940000000 && transfer.prefix() == "1/2  ");
	feed("[ewp-transfer]\"137\"\tNA\tNA\t1900000000\tfinished\t100%\n");
	feed("[ewp-transfer]\"137\"\tNA\tNA\t0\tdownloading\t0%\n");
	assert(transfer.prefix() == "1/2  ");
	feed("[ewp-transfer]\"140\"\tNA\t44000000\t1048576\tdownloading\t2%\n");
	assert(transfer.total() == 1944000000 && transfer.prefix() == "2/2  ");
	feed("[ewp-transfer]\"140\"\tNA\t44000000\t41000000\tfinished\t100%\n");
	assert(transfer.total() == 1941000000);
	feed("[ewp-plan][{\"format_id\":\"v\"},{\"format_id\":\"a\"}]\n");
	feed("[ewp-transfer]\"v\"\t8888\tNA\t1024\tdownloading\t11%\n");
	assert(!transfer.total());
	feed("[ewp-transfer]\"subtitle\"\t8888\tNA\t1024\tdownloading\t11%\n");
	assert(transfer.prefix().empty() && !transfer.total());
	feed("[ewp-plan]NA\n");
	feed("[ewp-transfer]\"muxed\"\tNA\t12345678\t1024\tdownloading\t0%\n");
	assert(transfer.prefix().empty() && !transfer.total());
	feed("[ewp-transfer]\"muxed\"\t4567890\tNA\t1024\tdownloading\t0%\n");
	assert(transfer.prefix().empty() && transfer.total() == 4567890);
	feed("[ewp-plan][]\n");
	std::string invalid {"[ewp-transfer]bad\n"};
	assert(!transfer.total() && !transfer.update(invalid) && invalid.empty());
	std::string normal {"[download] Destination: file.mp4\n"};
	assert(!transfer.update(normal));
}
