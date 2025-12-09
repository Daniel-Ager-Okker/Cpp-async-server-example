Name:           cpp-server
Version:        1.0.0
Release:        1%{?dist}
Summary:        Async C++ server example

License:        MIT
Source0:        %{name}-%{version}.tar.gz

BuildArch:      noarch
Requires(post): systemd
Requires(preun): systemd
Requires(postun): systemd

%description
Async C++ server application with systemd integration.

%prep
%setup -q

%install
install -d %{buildroot}%{_unitdir}

install -m 644 pkg-rpm/cpp-server %{buildroot}%{_unitdir}/
install -m 644 pkg-rpm/cpp-server.service %{buildroot}%{_unitdir}/

%systemd_post cpp-server.service

%preun
%systemd_preun cpp-server.service

%postun
%systemd_postun_with_restart cpp-server.service

%files
%defattr(-,root,root,-)
%{_unitdir}/cpp-server
%{_unitdir}/cpp-server.service
