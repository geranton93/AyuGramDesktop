// Stands in for the precompiled header, so that the archive can be compiled
// with nothing but Qt Core.
#pragma once

#include <QtCore/QDebug>
#include <QtCore/QFile>
#include <QtCore/QJsonObject>
#include <QtCore/QString>

#include <cstdio>
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <utility>
#include <vector>

template <typename Signature>
using Fn = std::function<Signature>;

struct LogText : QString {
	LogText(const char *text) : QString(QString::fromUtf8(text)) {
	}
};
#define LOG(message) \
	std::fprintf(stderr, "%s\n", (LogText message).toUtf8().constData())

namespace gsl {

template <typename Method>
struct FinalAction {
	~FinalAction() {
		method();
	}
	Method method;
};

template <typename Method>
[[nodiscard]] FinalAction<Method> finally(Method method) {
	return { std::move(method) };
}

} // namespace gsl

namespace crl {

template <typename Method>
void async(Method method) {
	method();
}

template <typename Method>
void on_main(Method method) {
	method();
}

} // namespace crl
